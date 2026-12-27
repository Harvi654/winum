#!/usr/bin/env python3
"""What the program waits for between two mouse moves. AI-assisted (Claude), LGPL-2.1-or-later.

   timeline-report.py DIRECTORY [SECONDS [DELAY]]     record now: SECONDS (15) after DELAY (10), while the program runs
   timeline-report.py FILE all                        the whole file

DIRECTORY has the logs of l4.sh, run with L4_TRACE=time. The newest timeline-*.txt in it is used, see timeline.c.
A step is the time from one mouse move that the program took to the next one. While the mouse is dragged without a stop, a long step is what is seen as stutter.
Prints names of functions of Wine's protocol, addresses inside of Wine's libraries, numbers and times only.
"""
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
    for title, group, rows in (("50 ms and longer", slow, 24), ("shorter than 50 ms", quick, 12)):
        print(f"-- steps of {title}: {len(group)}")
        if group:
            breakdown(group, callers, names, rows)
    print("-- the five longest")
    for step in sorted(steps, key=lambda s: -s[1])[:5]:
        print(f"at {(step[0] - step[1] - steps[0][0] + steps[0][1]) / 1e6:.1f} s")
        breakdown([step], callers, names, 5)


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
