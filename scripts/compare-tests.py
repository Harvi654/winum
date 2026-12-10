#!/usr/bin/env python3
# Original AI-assisted (Claude), LGPL-2.1-or-later.
# summarize LOGDIR            -> JSON on stdout: per dll.arch.unit the counts of the
#                                Wine test summary line and the failing source lines
# compare VANILLA SERIES [--require-complete] [--expect-units "DLL.ARCH.UNIT ..."]
#                        [--advisory-units "DLL.ARCH.UNIT ..."] [--known-flaky "FILE.c:LINE ..."]
#                             -> Markdown report on stdout; exit 1 when the
#                                series adds a failure location or a unit stops
#                                finishing, or a unit only the series has fails
#                                or does not finish (L2 regression), or when the two sides
#                                do not cover the same test groups; else exit 2
#                                when a pair is incomplete; else 0.
#                                A unit whose log has a "compositor=ended" line
#                                (scripts/test-wayland-zorder.sh) on either side
#                                is incomplete: not compared, the series'
#                                failures listed as evidence.
#                                --require-complete (a gate that needs every
#                                pair): also incomplete are a unit that finishes
#                                only with the series (vanilla timed out), a
#                                unit neither side finishes, and a unit only
#                                vanilla has, and a unit counts as finished
#                                only when its main process printed the
#                                summary (not only its child processes);
#                                --expect-units lists the units both sides
#                                must have (a missing one is incomplete);
#                                --advisory-units lists units whose incomplete
#                                pair is reported but does not make exit 2;
#                                --known-flaky lists failure locations
#                                (file.c:line) measured to flip on both sides,
#                                whose changes are listed but not counted.
#                                VANILLA/SERIES: a results JSON file, or a
#                                directory searched for results-*-<group>.json
#                                (one per CI job), merged.
import json, re, sys
from collections import Counter
from pathlib import Path

SUMMARY = re.compile(r'^[0-9a-f]+:(\w+): (\d+) tests executed \((\d+) marked as todo, (\d+) as flaky, (\d+) failures?\), (\d+) skipped')
FAIL = re.compile(r'^(\w+\.c:\d+): (Test (?:failed|succeeded inside todo block).*)')

def summarize(logdir):
    out = {}
    for log in sorted(Path(logdir).glob('*.log')):
        dll, arch, unit = log.stem.split('.', 2)
        r = {"finished": False, "tests": 0, "todo": 0, "flaky": 0, "failures": 0, "skipped": 0,
             "fail_at": Counter(), "fail_msg": {}, "exit": None, "summaries": []}
        for line in log.read_text(errors='replace').splitlines():
            m = SUMMARY.match(line)
            if m and m.group(1) == unit:
                r.update(finished=True, tests=int(m.group(2)), todo=int(m.group(3)),
                         flaky=int(m.group(4)), failures=int(m.group(5)), skipped=int(m.group(6)))
                r["summaries"].append((int(m.group(2)), int(m.group(5)), line.split(':', 1)[0].lower()))
            m = FAIL.match(line)
            if m:
                r["fail_at"][m.group(1)] += 1
                r["fail_msg"].setdefault(m.group(1), m.group(2)[:160])
            if line.startswith('exit='):
                r["exit"] = line[5:]
            if line.startswith('compositor=ended'):
                r["compositor_ended"] = True
            if line.startswith('winum-main-pid: '):
                r["main_pid"] = line.split()[1].lower()
            if line.startswith('winum-main-exit: '):
                r["main_exit"] = line.split()[1]
        r["fail_at"] = dict(r["fail_at"])
        # child processes print their own summary lines; the main process's
        # is the last one, with the most checks, and its failure count is the
        # exit status (capped at 255; no exit= line means 0). A log whose last
        # summary does not match the exit status ended in a child's summary:
        # the main process did not finish.
        sums = r.pop("summaries")
        if "main_pid" in r:
            # the runner's launcher named the main process: its summary, and
            # only its summary, marks a finished unit
            # only its summary marks a finished unit, and only when the
            # launcher saw the process exit afterwards (a summary followed by
            # a timeout or a kill has no exit line) with the status the
            # summary implies
            mine = [f for _, f, pid in sums if pid == r["main_pid"]]
            ex = r.get("main_exit")
            r["main_finished"] = bool(mine) and ex is not None and ex.isdigit() and \
                int(ex) == min(mine[-1], 255) and (r["exit"] or "0") == ex
        elif sums:
            last = sums[-1]
            ex = r["exit"] or "0"
            status = int(ex) if ex.isdigit() else -1
            # without the launcher's line: a heuristic, not proof of identity
            r["main_finished"] = (last[0] == max(t for t, _, _ in sums) and min(last[1], 255) == status)
        else:
            r["main_finished"] = False
        out[f"{dll}.{arch}.{unit}"] = r
    json.dump(out, sys.stdout, indent=1, sort_keys=True)

def load(path):
    """results JSON (file) or the merge of results-*.json under a directory;
    returns (results, set of group names)"""
    p = Path(path)
    files = sorted(p.rglob('results-*.json')) if p.is_dir() else [p]
    merged, groups = {}, set()
    for f in files:
        part = f.stem.split('-', 2)
        groups.add(part[2] if len(part) == 3 else 'all')
        for key, r in json.load(open(f)).items():
            if key in merged:
                sys.exit(f"{key} appears in two result files under {path}")
            merged[key] = r
    return merged, groups

def split_moved(gone, new):
    """Failures that a patch only moved: find the most common line offset
    between vanished and new locations of the same file (same count), and
    take every pair with that offset as moved. Returns (offset or None,
    moved new locations, remaining new, remaining gone)."""
    def parse(d):
        out = {}
        for k, n in d.items():
            f, _, line = k.rpartition(':')
            if line.isdigit():
                out[k] = (f, int(line), n)
        return out
    g, n = parse(gone), parse(new)
    offsets = {}
    for gk, (gf, gl, gc) in g.items():
        for nk, (nf, nl, nc) in n.items():
            if gf == nf and gc == nc and nl != gl:
                offsets[nl - gl] = offsets.get(nl - gl, 0) + 1
    if not offsets:
        return None, {}, dict(new), dict(gone)
    off = max(offsets, key=offsets.get)
    moved, rest_new, rest_gone = {}, dict(new), dict(gone)
    for gk, (gf, gl, gc) in g.items():
        nk = f"{gf}:{gl + off}"
        if nk in rest_new and rest_new[nk] == gc:
            moved[nk] = gc
            del rest_new[nk]
            del rest_gone[gk]
    if not moved:
        return None, {}, dict(new), dict(gone)
    return off, moved, rest_new, rest_gone

def new_failures(a, b):
    msgs = b.get("fail_msg", {})
    new_at = {k: n for k, n in b["fail_at"].items() if n > (a or {}).get("fail_at", {}).get(k, 0)}
    return ", ".join(f"{k} x{n}" + (f" ({msgs[k]})" if k in msgs else "") for k, n in sorted(new_at.items()))

def compare(vpath, spath, require_complete=False, expect_units=(), advisory_units=(), known_flaky=()):
    (v, vg), (s, sg) = load(vpath), load(spath)
    # with --require-complete a unit counts as finished only when its main
    # process printed the summary (not only its child processes)
    def fin(r):
        # the gate needs the launcher's main process ID; without it a unit
        # does not count as finished
        if require_complete:
            return bool(r.get("main_pid") and r.get("main_finished"))
        return r["finished"]
    if not vg or vg != sg:
        print("# L2: incomplete\n")
        print(f"Test groups differ: vanilla {sorted(vg)}, series {sorted(sg)}. No comparison made.")
        return 1
    regress, fixed, changed, moved, incomplete, flaky = [], [], [], [], [], []
    for key in sorted(set(expect_units) - (set(v) & set(s))):
        incomplete.append((key, "expected unit missing (%s)" % ", ".join(
            side for side, r in (("vanilla", v), ("series", s)) if key not in r)))
    for key in sorted(set(v) | set(s)):
        a, b = v.get(key), s.get(key)
        ended = [side for side, r in (("vanilla", a), ("series", b)) if r and r.get("compositor_ended")]
        if ended:
            text = "compositor ended (%s), not compared" % ", ".join(ended)
            if b:
                ev = new_failures(a, b)
                text += "; series exit %s%s" % (b["exit"], "; series failures not in vanilla: " + ev if ev else "")
            incomplete.append((key, text))
            continue
        if require_complete and a is not None and b is not None and not fin(a) and not fin(b):
            incomplete.append((key, "neither side finishes (exit %s, %s), not compared" % (a["exit"], b["exit"])))
            continue
        if a is None and key in expect_units:
            continue    # listed above as missing
        if a is None and b is not None:
            # a unit the patches added (new test file): vanilla has nothing to
            # compare with, so every failure in it, or not finishing, counts
            if not fin(b):
                regress.append((key, "new unit, does not finish with the series (exit %s)" % b["exit"]))
            elif b["fail_at"] or b["failures"]:
                msgs = b.get("fail_msg", {})
                regress.append((key, "new unit with failures: " + (", ".join(
                    f"{k} x{n}" + (f" ({msgs[k]})" if k in msgs else "")
                    for k, n in sorted(b["fail_at"].items())) or "%d failures" % b["failures"])))
            else:
                changed.append((key, f"only in series: {b['tests']} checks, {b['todo']} todo, 0 failures"))
            continue
        if b is None:
            if require_complete:
                if key not in expect_units:
                    incomplete.append((key, "only in vanilla, missing from the series"))
            else:
                changed.append((key, "only in vanilla"))
            continue
        if fin(a) and not fin(b):
            regress.append((key, "does not finish with the series (exit %s)" % b["exit"]))
            continue
        if require_complete and fin(b) and not fin(a):
            # vanilla stopped early (a timeout): the checks it never reached
            # would show up as new failures, so the pair is incomplete and
            # the gate stays closed until a re-run completes it
            ev = new_failures(a, b)
            incomplete.append((key, "vanilla does not finish (exit %s), the series does; not compared" % a["exit"] +
                               ("; series failures not in vanilla: " + ev if ev else "")))
            continue
        new_at = {k: n for k, n in b["fail_at"].items() if n > a["fail_at"].get(k, 0)}
        gone_at = {k: n for k, n in a["fail_at"].items() if n > b["fail_at"].get(k, 0)}
        # locations listed as known to flip on both sides are reported, not
        # counted, and kept out of the moved-line pairing
        fl = {k: n for k, n in new_at.items() if k in known_flaky}
        fl.update({k: -n for k, n in gone_at.items() if k in known_flaky})
        new_at = {k: n for k, n in new_at.items() if k not in known_flaky}
        gone_at = {k: n for k, n in gone_at.items() if k not in known_flaky}
        if fl:
            flaky.append((key, ", ".join(f"{k} {'fails only with the series' if n > 0 else 'fails only in vanilla'}"
                                         for k, n in sorted(fl.items()))))
        # a gate whose two sides run the same test sources compares exact
        # locations: pairing a vanished failure with a new one as "moved"
        # could hide a regression
        if require_complete:
            shift, moved_at = None, {}
        else:
            shift, moved_at, new_at, gone_at = split_moved(gone_at, new_at)
        if shift is not None:
            # a patch added lines to the test file: the same failures, moved
            moved.append((key, "same failures moved by %+d lines: " % shift +
                          ", ".join(f"{k} x{n}" for k, n in sorted(moved_at.items()))))
        if new_at:
            msgs = b.get("fail_msg", {})
            regress.append((key, "new failures: " + ", ".join(
                f"{k} x{n}" + (f" ({msgs[k]})" if k in msgs else "") for k, n in sorted(new_at.items()))))
        if gone_at:
            fixed.append((key, "fixed: " + ", ".join(sorted(gone_at))))
        if a["tests"] != b["tests"] and not new_at:
            changed.append((key, f"checks {a['tests']} -> {b['tests']}"))
    # an advisory unit's incomplete pair is listed but keeps nothing closed
    advisory = [(k, t) for k, t in incomplete if k in advisory_units]
    incomplete = [(k, t) for k, t in incomplete if k not in advisory_units]
    print("# L2: vanilla Wine against the winum series\n")
    print(f"Groups: {', '.join(sorted(sg))}. Units: {len(s)}. Regressions: {len(regress)}. "
          f"Fixed: {len(fixed)}. Moved: {len(moved)}. Other changes: {len(changed)}." +
          (f" Incomplete: {len(incomplete)}." if incomplete else "") +
          (f" Advisory, not comparable: {len(advisory)}." if advisory else "") +
          (f" Known flaky changes: {len(flaky)}." if flaky else "") + "\n")
    for title, rows in (("Regressions (new failure locations)", regress), ("Fixed", fixed),
                        ("Moved (test file patched, same failures)", moved), ("Other changes", changed)) + \
                       ((("Incomplete", incomplete),) if incomplete else ()) + \
                       ((("Advisory units, not comparable (do not block)", advisory),) if advisory else ()) + \
                       ((("Known flaky locations (listed with --known-flaky, not counted)", flaky),) if flaky else ()):
        print(f"## {title}\n")
        print("\n".join(f"- `{k}`: {t}" for k, t in rows) or "none")
        print()
    print("A regression may still be a timing-dependent test that fails on either side;")
    print("such units are re-run before a result is recorded on a patch page.")
    if incomplete:
        print("Incomplete pairs are not a pass: re-run until every pair is comparable.")
    return 1 if regress else 2 if incomplete else 0

if __name__ == "__main__":
    if sys.argv[1:2] == ["summarize"] and len(sys.argv) == 3:
        summarize(sys.argv[2])
    elif sys.argv[1:2] == ["compare"] and len(sys.argv) >= 4:
        opts, units, adv, flk, rest = sys.argv[4:], (), (), (), False
        while opts:
            if opts[0] == "--require-complete":
                rest, opts = True, opts[1:]
            elif opts[0] == "--expect-units" and len(opts) > 1:
                units, opts = tuple(opts[1].split()), opts[2:]
            elif opts[0] == "--advisory-units" and len(opts) > 1:
                adv, opts = tuple(opts[1].split()), opts[2:]
            elif opts[0] == "--known-flaky" and len(opts) > 1:
                flk, opts = tuple(opts[1].split()), opts[2:]
            else:
                sys.exit(f"unknown option {opts[0]}")
        sys.exit(compare(sys.argv[2], sys.argv[3], rest, units, adv, flk))
    else:
        sys.exit("usage: compare-tests.py summarize LOGDIR | "
                 "compare VANILLA SERIES [--require-complete] [--expect-units LIST] [--advisory-units LIST] [--known-flaky LOCATIONS]")
