#!/usr/bin/env python3
"""Who works and who waits while the mouse draws. AI-assisted (Claude), LGPL-2.1-or-later.

   busy-report.py [SECONDS [DELAY]]

Run it in a second terminal next to l4.sh, without L4_TRACE. After DELAY seconds (10) it looks for SECONDS (15) at the threads of the program,
of wineserver and of the compositor, 20 times a second, in /proc. It changes nothing and does not stop anything.
Prints for each thread how much of one processor it used, on average and in its busiest half second, and what the main thread of
Inventor did in each half second: a thread near 100% computes; if nobody does, all wait for something else.
Prints names of threads, numbers and times only.
"""
import collections
import os
import pathlib
import sys
import time

STEP = .05
SLICE = .5
PROGRAMS = ("Inventor.exe", "acad.exe", "wineserver", "kwin_wayland", "Hyprland", "msedgewebview2.")
TICK = os.sysconf("SC_CLK_TCK")


def read(path):
    try:
        return pathlib.Path(path).read_text(errors="replace")
    except OSError:     # it ended
        return ""


def processes():
    found = {}
    for entry in os.listdir("/proc"):
        if entry.isdigit():
            name = read(f"/proc/{entry}/comm").strip()
            if name in PROGRAMS or name.startswith("msedgewebview2"):
                found[int(entry)] = name
    return found


def thread_times(pids):
    """(pid, tid) -> name, state, processor time in seconds"""
    result = {}
    for pid in pids:
        try:
            tids = os.listdir(f"/proc/{pid}/task")
        except OSError:
            continue
        for tid in tids:
            text = read(f"/proc/{pid}/task/{tid}/stat")
            if ")" not in text:
                continue
            name, rest = text[text.index("(") + 1:text.rindex(")")], text[text.rindex(")") + 2:].split()
            result[pid, int(tid)] = name, rest[0], (int(rest[11]) + int(rest[12])) / TICK
    return result


def gpu():
    values = [read(path).strip() for path in pathlib.Path("/sys/class/drm").glob("card*/device/gpu_busy_percent")]
    return max((int(v) for v in values if v.isdigit()), default=None)


def watch(seconds, pids):
    start = time.monotonic()
    base = last = thread_times(pids)
    slices, loads, states, spent = [], [], collections.defaultdict(collections.Counter), 0
    edge = start
    while (now := time.monotonic()) - start < seconds:
        time.sleep(STEP)
        for pid in pids:    # the main threads only, that is cheap
            if text := read(f"/proc/{pid}/stat"):
                states[len(slices)][pid, text[text.rindex(")") + 2]] += 1
        if (value := gpu()) is not None:
            loads.append((len(slices), value))
        if (now := time.monotonic()) - edge >= SLICE:
            current = thread_times(pids)
            slices.append({key: (value[2] - last[key][2]) / (now - edge) for key, value in current.items() if key in last})
            last, edge = current, now
    spent = edge - start
    return base, last, slices, states, loads, spent


def main(seconds, delay):
    pids = processes()
    main_pids = [pid for pid, name in pids.items() if name in ("Inventor.exe", "acad.exe")]
    if not main_pids:
        sys.exit("No Inventor.exe or acad.exe is running.")
    for left in range(delay, 0, -1):
        print(f"\rDraw in {left:2d} s, and do not stop for {seconds} s ", end="", flush=True)
        time.sleep(1)
    print("\rNow draw.                                      ", flush=True)
    base, last, slices, states, loads, spent = watch(seconds, pids)
    if not slices:
        sys.exit("Too short.")
    print(f"seconds={spent:.1f} processors={os.cpu_count()} processes=" + " ".join(f"{n}:{c}" for n, c in sorted(collections.Counter(pids.values()).items())))
    rows = []
    for key, value in last.items():
        if key in base:
            used = [part.get(key, 0) for part in slices]
            rows.append(((value[2] - base[key][2]) / spent, max(used), key, value[0]))
    print("average  highest  process / thread")
    for average, highest, (pid, tid), name in sorted(rows, reverse=True)[:14]:
        if highest >= .03:
            print(f"  {average * 100:4.0f}%   {highest * 100:4.0f}%   {pids[pid]} / {'main thread' if pid == tid else name}")
    server = [pid for pid, name in pids.items() if name == "wineserver"]
    pid = max(main_pids, key=lambda p: last.get((p, p), ("", "", 0))[2])
    print("each half second: main thread / all threads of the program / wineserver" + (" / graphics card" if loads else "") + ", in %; the state of the main thread")
    for n, part in enumerate(slices):
        total = sum(value for key, value in part.items() if key[0] == pid)
        line = f"  {n * SLICE:4.1f}s {part.get((pid, pid), 0) * 100:4.0f} {total * 100:5.0f} {sum(v for k, v in part.items() if k[0] in server) * 100:4.0f}"
        if loads:
            values = [v for i, v in loads if i == n]
            line += f" {sum(values) / len(values):4.0f}" if values else "    -"
        print(line + "  " + " ".join(f"{state}{count}" for (p, state), count in sorted(states[n].items()) if p == pid))


if __name__ == "__main__":
    try:
        numbers = [int(value) for value in sys.argv[1:]]
    except ValueError:
        numbers = [0, 0, 0]
    if len(numbers) > 2 or any(n < 0 or n > 300 for n in numbers):
        sys.exit(__doc__)
    main(*(numbers + [15, 10][len(numbers):]))
