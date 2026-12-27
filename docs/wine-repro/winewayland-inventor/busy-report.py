#!/usr/bin/env python3
"""Who works and who waits while the mouse draws. AI-assisted (Claude), LGPL-2.1-or-later.

   busy-report.py [--pid PID] [SECONDS [DELAY]]

Run it in a second terminal next to l4.sh, without L4_TRACE. After DELAY seconds (10) it looks for SECONDS (15) at the threads of the program,
of wineserver and of the compositor, 20 times a second, in /proc. It changes nothing and does not stop anything.
PID: which Inventor or AutoCAD is meant, if more than one runs. Processes and threads that start or end while it looks are part of it. What a thread did
before it was first seen or after it was last seen, up to half a second each, is missing; that of its whole process is not.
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


def process_times(pids):
    """pid -> processor time in seconds, with that of the threads that have ended"""
    result = {}
    for pid in pids:
        text = read(f"/proc/{pid}/stat")
        if ")" in text:
            rest = text[text.rindex(")") + 2:].split()
            result[pid] = (int(rest[11]) + int(rest[12])) / TICK
    return result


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
    """pids gets the processes that start in the meantime"""
    start = time.monotonic()
    last, whole = thread_times(pids), process_times(pids)
    used, names = collections.defaultdict(float), {key: value[0] for key, value in last.items()}
    slices, totals, loads, states, spent = [], [], [], collections.defaultdict(collections.Counter), 0
    edge = start
    while (now := time.monotonic()) - start < seconds:
        time.sleep(STEP)
        for pid in pids:    # the main threads only, that is cheap
            if text := read(f"/proc/{pid}/stat"):
                states[len(slices)][pid, text[text.rindex(")") + 2]] += 1
        if (value := gpu()) is not None:
            loads.append((len(slices), value))
        if (now := time.monotonic()) - edge >= SLICE:
            pids.update(processes())
            current, now_whole = thread_times(pids), process_times(pids)
            part = {}
            for key, value in current.items():
                # a number that is used again for another thread starts from zero
                before = last[key][2] if key in last and last[key][2] <= value[2] else 0 if key[0] in whole else value[2]
                part[key] = (value[2] - before) / (now - edge)
                used[key] += value[2] - before
                names[key] = value[0]
            slices.append(part)
            totals.append({pid: (value - whole[pid]) / (now - edge) for pid, value in now_whole.items() if pid in whole})
            last, whole, edge = current, now_whole, now
    spent = edge - start
    return used, names, slices, totals, states, loads, spent


def main(seconds, delay, pid=None):
    pids = processes()
    main_pids = [p for p, name in pids.items() if name in ("Inventor.exe", "acad.exe")]
    if not main_pids:
        sys.exit("No Inventor.exe or acad.exe is running.")
    if pid is None and len(main_pids) > 1:
        sys.exit("More than one runs, choose one with --pid: " + " ".join(f"{p}:{pids[p]}" for p in main_pids))
    pid = pid or main_pids[0]
    if pid not in main_pids:
        sys.exit(f"{pid} is not an Inventor.exe or acad.exe that runs.")
    for left in range(delay, 0, -1):
        print(f"\rDraw in {left:2d} s, and do not stop for {seconds} s ", end="", flush=True)
        time.sleep(1)
    print("\rNow draw.                                      ", flush=True)
    used, names, slices, totals, states, loads, spent = watch(seconds, pids)
    if not slices:
        sys.exit("Too short.")
    print(f"seconds={spent:.1f} processors={os.cpu_count()} processes=" + " ".join(f"{n}:{c}" for n, c in sorted(collections.Counter(pids.values()).items())))
    rows = []
    for key, value in used.items():
        rows.append((value / spent, max(part.get(key, 0) for part in slices), key, names[key]))
    print("average  highest  process / thread")
    for average, highest, (owner, tid), name in sorted(rows, reverse=True)[:14]:
        if highest >= .03:
            print(f"  {average * 100:4.0f}%   {highest * 100:4.0f}%   {pids[owner]} / {'main thread' if owner == tid else name}{'' if (owner, tid) in slices[-1] else ' (ended)'}")
    server = [pid for pid, name in pids.items() if name == "wineserver"]
    unseen = sum(part.get(pid, 0) for part in totals) - sum(value for part in slices for key, value in part.items() if key[0] == pid)
    print(f"threads of the program that came and went between two looks: {max(unseen, 0) / len(slices) * 100:.0f}% on average")
    print("each half second: main thread / all threads of the program / wineserver" + (" / graphics card" if loads else "") + ", in %; the state of the main thread")
    for n, part in enumerate(slices):
        total = totals[n].get(pid, 0)
        line = f"  {n * SLICE:4.1f}s {part.get((pid, pid), 0) * 100:4.0f} {total * 100:5.0f} {sum(v for k, v in part.items() if k[0] in server) * 100:4.0f}"
        if loads:
            values = [v for i, v in loads if i == n]
            line += f" {sum(values) / len(values):4.0f}" if values else "    -"
        print(line + "  " + " ".join(f"{state}{count}" for (p, state), count in sorted(states[n].items()) if p == pid))


if __name__ == "__main__":
    arguments, chosen = sys.argv[1:], None
    try:
        if arguments[:1] == ["--pid"]:
            chosen, arguments = int(arguments[1]), arguments[2:]
        numbers = [int(value) for value in arguments]
    except (ValueError, IndexError):
        numbers = [0, 0, 0]
    if len(numbers) > 2 or any(n < 0 or n > 300 for n in numbers):
        sys.exit(__doc__)
    main(*(numbers + [15, 10][len(numbers):]), chosen)
