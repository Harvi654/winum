#!/usr/bin/env python3
"""What the program waits for between two mouse moves. AI-assisted (Claude), LGPL-2.1-or-later.

   timeline-report.py DIRECTORY [SECONDS [DELAY]]     record now: SECONDS (15) after DELAY (10), while the program runs
   timeline-report.py FILE all                        the whole file

DIRECTORY has the logs of l4.sh, run with L4_TRACE=time. The newest timeline-*.txt in it is used, see timeline.c.
A step is the time from one mouse move that the program took to the next one. While the mouse is dragged without a stop, a long step is what is seen as stutter.
After that, from events-*.txt: when the compositor sent the moves and how old they were when Wine read them, how often each surface got a new image, and
who waited for a lock of the Wayland driver.
Prints names of functions of Wine's protocol, of threads, addresses inside of Wine's libraries, numbers and times only.
"""
import bisect
import collections
import pathlib
import sys
import time

LONGEST = 3e6       # longer: the mouse did not move
IOCTLS = {0x81: "ntsync release", 0x82: "ntsync wait any", 0x83: "ntsync wait all", 0x88: "ntsync event set", 0x89: "ntsync event reset"}


def requests():
    path = pathlib.Path(__file__).with_name("requests-11.23.txt")
    return dict((int(n), name) for n, name in (line.split() for line in path.read_text().splitlines() if line[0] != "#"))


def load(path, first, last):
    """steps: when, duration, cpu, age, {(kind, number, caller): [count, time, longest]}"""
    callers, steps, step = {}, [], None
    with open(path, errors="replace") as file:
        for line in file:
            part = line.split()
            try:
                if part[0] == "A":
                    callers[part[1]] = f"{part[2]}+{part[3]}"
                elif part[0] == "M":
                    when, duration, cpu, age = map(int, part[1:5])
                    step = (when, duration, cpu, age, {}) if first <= when - duration and when <= last else None
                    if step:
                        steps.append(step)
                elif step:
                    step[4][part[0], int(part[1]), part[2]] = [int(part[3]), int(part[4]), int(part[5])]
            except (IndexError, ValueError):    # it was cut while it was written
                step = None
    return callers, [s for s in steps if s[1] <= LONGEST]


def breakdown(steps, callers, names, rows):
    duration, cpu = sum(s[1] for s in steps), sum(s[2] for s in steps)
    total = collections.defaultdict(lambda: [0, 0, 0])
    for step in steps:
        for key, (count, spent, longest) in step[4].items():
            entry = total[key]
            entry[0] += count
            entry[1] += spent
            entry[2] = max(entry[2], longest)
    kinds = collections.Counter()
    for (kind, _, _), (count, spent, _) in total.items():
        kinds[kind] += spent
    asked = sum(v[0] for k, v in total.items() if k[0] == "q")
    n = len(steps)
    print(f"  a step takes {duration / n / 1000:.1f} ms: computing {cpu / n / 1000:.1f}, {asked / n:.0f} requests to wineserver {kinds['q'] / n / 1000:.1f}, "
          f"waits of windows {kinds['w'] / n / 1000:.1f}, other waits {sum(kinds[k] for k in 'isnp') / n / 1000:.1f}")
    merged = collections.defaultdict(lambda: [0, 0, 0, collections.Counter()])
    for (kind, number, caller), (count, spent, longest) in total.items():
        name = {"q": names.get(number, str(number)), "w": f"wait for {number} objects", "i": "ioctl " + (IOCTLS.get(number & 0xff, "") if number >> 8 & 0xff == 0x4e else "") + f" {number:#x}",
                "s": "futex" if number == 202 else f"syscall {number}", "n": "sleep", "p": "poll" if number else "read"}[kind]
        entry = merged[name]
        entry[0] += count
        entry[1] += spent
        entry[2] = max(entry[2], longest)
        entry[3][callers.get(caller, "ntdll" if caller == "0" else "?")] += count
    print("    times  ms in a step  longest ms  what, and from where")
    for name, (count, spent, longest, where) in sorted(merged.items(), key=lambda x: -x[1][1])[:rows]:
        print(f"  {count / n:7.1f} {spent / n / 1000:9.2f} {longest / 1000:11.1f}   {name}   " + " ".join(f"{w}:{c / n:.1f}" for w, c in where.most_common(3)))


def load_events(path, first, last):
    found = collections.defaultdict(list)
    try:
        file = open(path, errors="replace")
    except OSError:
        return found
    with file:
        for line in file:
            part = line.split()
            try:
                if part[0] == "D":
                    found["D"].append(int(part[1]))
                elif first <= int(part[1]) <= last:
                    found[part[0]].append([int(part[1])] + part[2:])
            except (IndexError, ValueError):
                pass
    return found


def gaps(times):
    return [(b - a, a, b) for a, b in zip(times, times[1:])]


def between(times, first, last):
    return bisect.bisect_right(times, last) - bisect.bisect_left(times, first)


def report_events(path, first, last, steps):
    found = load_events(path, first, last)
    pid = path.stem.split("-")[1]

    def thread(tid):
        try:
            return f"{pathlib.Path(f'/proc/{pid}/task/{tid}/comm').read_text().strip()}:{tid}"
        except OSError:
            return str(tid)

    moves = sorted((e[0], int(e[1]) * 1000, int(e[2])) for e in found["E"])
    if len(moves) < 5:
        print(f"-- the compositor: only {len(moves)} mouse moves were seen")
        return
    times = [m[0] for m in moves]
    base = min(m[0] - m[1] for m in moves)
    late = sorted(m[0] - m[1] - base for m in moves)
    print(f"-- the mouse on its way: {len(moves)} moves from the compositor, {len(moves) / max(times[-1] - times[0], 1) * 1e6:.0f} a second")
    print(f"  how old a move was when Wine read it: middle={late[len(late) // 2] / 1000:.0f} ms, one of a hundred is over {late[len(late) * 99 // 100] / 1000:.0f} ms, "
          f"oldest={late[-1] / 1000:.0f} ms (more than the shortest)")
    print(f"  longest work on one move={max(m[2] for m in moves) / 1000:.1f} ms")
    breaks = [(b[0] - a[0], b[1] - a[1], a[0], b[0]) for a, b in zip(moves, moves[1:]) if b[0] - a[0] >= 50000]
    behind = [x for x in breaks if x[1] < x[0] / 2]
    print(f"  pauses of 50 ms and longer: {len(breaks)}. {len(behind)} of them were not in the mouse: the moves had been made and came late. "
          f"In the other {len(breaks) - len(behind)} the compositor has no move of that time")
    for pause, own, start, _ in sorted(breaks, reverse=True)[:8]:
        print(f"    at {(start - first) / 1e6:5.1f} s  {pause / 1000:4.0f} ms, by the time of the compositor {own / 1000:.0f} ms")
    slow = [s for s in steps if s[1] >= 50000]
    lost = sum(found["D"])
    if lost or found["P"]:
        print(f"  steps of 50 ms and longer without a move from the compositor: inconclusive, {lost} lines were lost" + (" and a pointer was not recorded" if found["P"] else ""))
    else:
        inside = [between(times, s[0] - s[1] + 5000, s[0] - 5000) for s in slow]
        print(f"  of the {len(slow)} steps of 50 ms and longer, {inside.count(0)} had no move from the compositor in between, {inside.count(1)} had one, "
              f"{len(inside) - inside.count(0) - inside.count(1)} had more")
    print("-- new images that were given to each surface. Whether and when the compositor showed them is not known")
    surfaces = collections.defaultdict(list)
    for when, surface, tid in found["I"]:
        surfaces[surface, tid].append(when)
    for (surface, tid), images in sorted(surfaces.items(), key=lambda x: -len(x[1]))[:6]:
        images.sort()
        between_images = gaps(images)
        if not between_images:
            continue
        order = sorted(g[0] for g in between_images)
        # the picture stood still, although the mouse moved
        still = [(g, a) for g, a, b in between_images if g >= 50000 and between(times, a, b) >= g / 10000]
        print(f"  surface {surface} by {thread(tid)}: {len(images)} images, middle={order[len(order) // 2] / 1000:.0f} ms, one of ten is over {order[len(order) * 9 // 10] / 1000:.0f} ms, "
              f"longest={order[-1] / 1000:.0f} ms. 50 ms and longer under a moving mouse: {len(still)}"
              + "".join(f"  {g / 1000:.0f} ms at {(a - first) / 1e6:.1f} s" for g, a in sorted(still, reverse=True)[:5]))
    away = [int(b[1]) for b in found["B"]]
    print(f"-- the thread that reads the events was away for more than 3 ms: {len(away)} times, longest={max(away, default=0) / 1000:.0f} ms")
    print(f"-- waits of more than 2 ms for a lock of the driver: {len(found['L'])}")
    for when, waited, caller, holder, taken, held in sorted(found["L"], key=lambda x: -int(x[1]))[:8]:
        print(f"    at {(when - first) / 1e6:5.1f} s  {int(waited) / 1000:.0f} ms at winewayland.so+{caller}. {thread(holder)} had it for {int(held) / 1000:.0f} ms, from +{taken}")
    if found["D"]:
        print(f"lost lines={lost} (whole file). The numbers of moves, images and waits above are too low by some of them, and a pause may be one")


def report(path, first, last):
    callers, steps = load(path, first, last)
    if len(steps) < 5:
        sys.exit(f"Only {len(steps)} mouse moves were recorded. Was the mouse moved inside of the window?")
    names = requests()
    order = sorted(s[1] for s in steps)
    spent = sum(order)
    print(f"steps={len(steps)} in {spent / 1e6:.1f} s, middle={order[len(order) // 2] / 1000:.0f} ms, one of ten is over {order[len(order) * 9 // 10] / 1000:.0f} ms, longest={order[-1] / 1000:.0f} ms")
    limits = [0, 17, 34, 50, 100, 250, 1000, 3001]
    print("steps by length: " + "  ".join(f"{a}-{b} ms:{sum(a * 1000 <= d < b * 1000 for d in order)}" for a, b in zip(limits, limits[1:])))
    base = min(s[3] for s in steps)
    late = sorted(s[3] - base for s in steps)
    print(f"a move waits until it is taken: middle={late[len(late) // 2] / 1000:.0f} ms, longest={late[-1] / 1000:.0f} ms (more than the shortest)")
    slow, quick = [s for s in steps if s[1] >= 50000], [s for s in steps if s[1] < 50000]
    for title, group, rows in (("50 ms and longer", slow, 8), ("shorter than 50 ms", quick, 6)):
        print(f"-- steps of {title}: {len(group)}")
        if group:
            breakdown(group, callers, names, rows)
    print("-- the three longest")
    for step in sorted(steps, key=lambda s: -s[1])[:3]:
        print(f"at {(step[0] - step[1] - steps[0][0] + steps[0][1]) / 1e6:.1f} s")
        breakdown([step], callers, names, 3)
    start = steps[0][0] - steps[0][1]
    report_events(path.with_name(path.name.replace("timeline-", "events-")), max(first, start), min(last, steps[-1][0]), steps)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    path, rest = pathlib.Path(sys.argv[1]), sys.argv[2:]
    if rest == ["all"]:
        return report(path, 0, 1 << 62)
    try:
        seconds, delay = (list(map(int, rest)) + [15, 10][len(rest):])
    except ValueError:
        sys.exit(__doc__)
    files = sorted(path.rglob("timeline-*.txt"), key=lambda p: p.stat().st_mtime)
    if not files:
        sys.exit("No timeline-*.txt. Start Inventor with L4_TRACE=time first.")
    for left in range(delay, 0, -1):
        print(f"\rDraw in {left:2d} s, and do not stop for {seconds} s ", end="", flush=True)
        time.sleep(1)
    print("\rNow draw.                                      ", flush=True)
    first = time.monotonic()
    time.sleep(seconds)
    last = time.monotonic()
    print("Done. One more short move with the mouse, please.", flush=True)
    time.sleep(3)
    files.sort(key=lambda p: p.stat().st_mtime)
    return report(files[-1], first * 1e6, last * 1e6)


if __name__ == "__main__":
    main()
