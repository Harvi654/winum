"""Review palette traffic across a saved messages run without printing raw identifiers."""
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from messages import error, received, sent
from pause import MASK, prefix


def summarize(lines):
    first = {}
    apps = set()
    last_msg = {}
    marks = defaultdict(list)
    bursts = []
    seen = defaultdict(set)
    browser = set()
    sends = {}
    rows = []
    origin = esc = None
    for line in lines:
        if not any(token in line for token in (':keyboard_handle_key ', ':loaddll:', ' got type ',
                                               ':msg:')):
            continue
        m = prefix.match(line)
        if not m:
            continue
        sec, ms, pid, tid, fn, data = m.groups()
        tick = int(sec)*1000 + int(ms)
        if origin is None:
            origin = tick
        now = ((tick-origin + 2**31) & MASK) - 2**31
        if ':msg:' in line:
            last_msg[pid] = now
        if ':loaddll:' in line and data.startswith('Loaded '):
            first.setdefault(pid, tid)
            if re.search(r'[\\/]msedgewebview2\.exe" at ', data, re.I):
                browser.add(pid)
            if re.search(r'[\\/]acad\.exe" at ', data, re.I):
                apps.add(pid)
        elif fn == 'keyboard_handle_key' and re.search(r' key=1 scan=\S+ state=0x1\b', data):
            if esc is None:
                esc, app = now, pid
        elif data.startswith('got type '):
            event = re.match(r'got type \d+ msg (10|112|201|a1) .* wp ([0-9a-f]+) ', data)
            if event:
                msg, wp = event.groups()
                if msg != '112' or int(wp, 16) & 0xfff0 == 0xf060:
                    kind = 'click' if msg in ('201', 'a1') else 'close'
                    if not marks[pid] or marks[pid][-1] != (now, kind):
                        marks[pid].append((now, kind))
            m = received.match(data)
            if not m:
                continue
            if re.fullmatch(r'(?:0x)?[0-9a-f]+', m[1]):
                seen[int(m[1], 16)].add(pid)
        elif fn in ('send_inter_thread_message', 'retrieve_reply'):
            m = sent.match(data)
            if not m or m[2] not in ('310', '30f') or not re.fullmatch(r'(?:0x)?[0-9a-f]+', m[1]):
                continue
            key = pid, tid, m.groups()
            if fn == 'send_inter_thread_message':
                sends[key] = now
            elif result := error.search(data):
                start = sends.pop(key, None)
                rows.append((pid, tid, now, start, m[2], int(m[1], 16), int(m[3], 16), int(result[1])))
    if esc is None:
        if len(apps) != 1:
            print('esc_marker=missing acad_pid=ambiguous')
            return
        app, = apps
    if app not in last_msg:
        print('acad_msg_trace=missing')
        return
    print(f'esc_ms={esc if esc is not None else "none"} last_acad_msg_ms={last_msg[app]}')
    targets = {}
    phases = defaultdict(Counter)
    details = defaultdict(Counter)
    sources = defaultdict(set)
    slow = []
    for pid, tid, stop, start, msg, hwnd, wp, status in rows:
        if pid != app:
            continue
        phase = 'whole' if esc is None else 'before' if stop < esc else 'first10' if stop < esc+10000 else 'later'
        c = phases[phase]
        if msg == '30f':
            c['query'] += 1
            continue
        c['replies'] += 1
        if start is not None:
            c['paired'] += 1
        if status != 258:
            continue
        c['timeout'] += 1
        if start is not None:
            c['timeout_ms'] += stop-start
            if tid == first.get(pid):
                if not bursts or start - bursts[-1][1] > 250:
                    bursts.append([start, stop, 1, stop-start])
                else:
                    bursts[-1][1] = stop
                    bursts[-1][2] += 1
                    bursts[-1][3] += stop-start
        sources[phase].add(wp)
        c['startup_thread'] += tid == first.get(pid)
        details[hwnd][phase] += 1
        slow.append((phase, hwnd))
    # Assign the Esc targets first even if the same handle timed out earlier.
    for phase, hwnd in sorted(slow, key=lambda x: x[0] != 'first10'):
        targets.setdefault(hwnd, len(targets)+1)
    periods = ('whole',) if esc is None else ('before', 'first10', 'later')
    for phase in periods:
        c = phases[phase]
        print(f'{phase} query_replies={c["query"]} palette_replies={c["replies"]} paired={c["paired"]} '
              f'timeouts={c["timeout"]} timeout_ms={c["timeout_ms"]} '
              f'startup_timeouts={c["startup_thread"]} distinct_wparam={len(sources[phase])}')
    print(f'targets={len(targets)}')
    for hwnd, alias in list(targets.items())[:12]:
        scopes = sorted({'acad' if pid == app else 'webview' if pid in browser else 'other'
                         for pid in seen[hwnd]})
        c = details[hwnd]
        counts = ' '.join(f'{phase}={c[phase]}' for phase in periods)
        print(f'W{alias} {counts} '
              f'dequeued_in={",".join(scopes) or "unknown"}')

    for start, stop, count, duration in bursts[:20]:
        print(f'burst_ms={start}..{stop} count={count} wait_ms={duration}')
    print('recent_markers_ms=' + ' '.join(f'{kind}@{t}' for t, kind in marks[app][-12:]))


def compare(folder):
    # The original runner produces summary.txt after launch. Ignore earlier trials.
    summary = folder / 'summary.txt'
    later = sorted((p for p in folder.parent.glob('acad.*/summary.txt')
                    if p.stat().st_mtime_ns > summary.stat().st_mtime_ns),
                   key=lambda p: p.stat().st_mtime_ns)
    for label, path in [('original', summary), ('next', later[0] if later else None)]:
        print(label)
        if path is None:
            print('no_later_summary')
            continue
        logs = list(path.parent.glob('autocad-*.log'))
        if len(logs) != 1:
            print('expected_one_log')
            continue
        with logs[0].open(errors='replace') as trace:
            summarize(trace)


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == '--compare':
        compare(Path(sys.argv[2]))
        sys.exit(0)
    logs = list(Path(sys.argv[1]).glob('autocad-*.log'))
    if len(logs) != 1:
        sys.exit('Expected one AutoCAD log in the messages directory.')
    with logs[0].open(errors='replace') as trace:
        summarize(trace)
