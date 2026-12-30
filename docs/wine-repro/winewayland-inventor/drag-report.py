#!/usr/bin/env python3
"""What happens between two steps of a narrow window that is dragged. AI-assisted (Claude), original code; LGPL-2.1-or-later.

   drag-report.py LOG_DIRECTORY...

For runs of l4.sh with L4_TRACE=layers. Such a window, up to 16 points wide, is the edge of Inventor's model tree.
A silence is the time from one line of the trace to the next one of the same thread. The names are the functions of Wine that
wrote the two lines. The thread can have done anything in between that isn't traced, so a silence is no proof of a wait.
Writing the trace takes time as well. For each window that is silent after NtUserGetDCEx it also prints what came right before
and after, its size, and how long the same window kept its DC at other times. Two windows that are moved together are one drag.
Printed are names of functions, sizes, counts and times, no titles.
"""
import bisect
import collections
import pathlib
import re
import statistics
import sys

LINE = re.compile(r'^\s*(\d+\.\d+):([0-9a-f]{4,8}):([0-9a-f]{4,8}):trace:win:(\S+)\s?(.*)$')
MOVE = re.compile(r'hwnd (\S+), after \S+, (-?\d+),(-?\d+) \((-?\d+)x(-?\d+)\), flags (\S+)')
WINDOW = re.compile(r'(?:hwnd |window |updating |\(|^)(0x[0-9a-f]+)')
CREATE = re.compile(r'ex_style (\S+), .*, style (\S+), x (-?\d+), y (-?\d+), cx (-?\d+), cy (-?\d+), parent')
LONG, SILENT, PAUSE = .06, .03, .5      # a long step, a silence in it, and the end of a drag, in seconds


def held(events, sizes, surfaces, drags):
    """How long the thread kept the DC of each window, for those where it was silent meanwhile."""
    spans, around = collections.defaultdict(list), collections.defaultdict(collections.Counter)
    for i, (now, function, _, hwnd) in enumerate(events[:-1]):
        after = events[i + 1]
        if function != 'NtUserGetDCEx' or not any(d[0] <= now <= d[-1] for d in drags):
            continue
        if after[1] == 'release_dc' and after[3] == hwnd:
            spans[hwnd].append(after[0] - now)
            if after[0] - now >= SILENT:
                near = lambda part: ' > '.join(e[1] + ('' if e[3] == hwnd else ' of another' if e[3] else '') for e in part)
                around[hwnd]['before: ' + near([e for e in events[max(0, i - 12):i] if e[1] != 'NtUserGetDCEx'][-5:])] += 1
                around[hwnd]['after: ' + near(events[i + 2:i + 7])] += 1
    for hwnd, found in sorted(spans.items(), key=lambda x: -sum(x[1])):
        if not around[hwnd]:
            continue
        silent = sorted(s for s in found if s >= SILENT)
        print(f'  {"window " + hwnd if hwnd else "the screen"}, last size {sizes.get(hwnd, "not known")}, {"has" if hwnd in surfaces else "no"} surface of its own for 3D: its DC was kept {len(found)} times, '
              f'{len(silent)} of them silent for {silent[0] * 1000:.0f} to {silent[-1] * 1000:.0f} ms, the others up to {max([s for s in found if s < SILENT], default=0) * 1000:.0f} ms')
        for text, count in around[hwnd].most_common(6):
            print(f'    {count} times {text}')


def report(directory):
    directory = pathlib.Path(directory)
    logs = [directory] if directory.is_file() else sorted([*directory.glob('inventor-*.log'), *directory.glob('autocad-*.log')], key=lambda p: p.stat().st_size)
    print(f'== {directory.name}')
    threads, width, moves, places = collections.defaultdict(list), {}, collections.defaultdict(list), {}
    sizes, surfaces, pending, first = {}, set(), {}, None
    for path in logs[-1:]:
        for line in path.open(errors='replace'):
            if not (match := LINE.match(line)):
                continue
            now, thread, function, text = float(match[1]), (match[2], match[3]), match[4], match[5]
            first = now if first is None else first
            now -= first
            step = None
            hwnd = found[1] if (found := WINDOW.search(text)) else None
            if function == 'NtUserCreateWindowEx' and (create := CREATE.search(text)):
                pending[thread] = f'{create[5]}x{create[6]}'
            elif function == 'NtUserCreateWindowEx' and (created := re.match(r'(?:created window|hwnd) (0x[0-9a-f]+)', text)) and thread in pending:
                sizes[created[1]] = pending.pop(thread)
            elif function == 'client_surface_update_locked' and hwnd:
                surfaces.add(hwnd)
            window = hwnd
            if function in ('NtUserSetWindowPos', 'NtUserEndDeferWindowPosEx') and (move := MOVE.match(text)):
                hwnd, flags = (thread[0], move[1]), int(move[6], 16)
                if not flags & 1:
                    width[hwnd] = int(move[4])
                    sizes[move[1]] = f'{move[4]}x{move[5]}'
                step = move[1] + (' size' if not flags & 1 else ' place' if not flags & 2 else ' state')
                if not flags & 2 and width.get(hwnd, 99) <= 16 and places.get(hwnd) != (move[2], move[3]):
                    places[hwnd] = move[2], move[3]
                    moves[hwnd, thread].append(now)
            threads[thread].append((now, function, step, window))
    shown, seen, by_thread = 0, [], collections.defaultdict(list)
    for (hwnd, thread), times in moves.items():
        drags = [[times[0]]]
        for now in times[1:]:
            if now - drags[-1][-1] > PAUSE:
                drags.append([])
            drags[-1].append(now)
        events, stamps = threads[thread], [e[0] for e in threads[thread]]
        for drag in drags:
            if len(drag) < 8:
                continue
            if any(abs(drag[0] - a) < .05 and abs(drag[-1] - b) < .05 for a, b in seen):
                continue
            seen.append((drag[0], drag[-1]))
            by_thread[thread].append(drag)
            shown += 1
            gaps = [b - a for a, b in zip(drag, drag[1:])]
            print(f'-- drag {shown}, at {drag[0]:.2f}: {len(drag)} places in {drag[-1] - drag[0]:.2f} s, {len(gaps) / (drag[-1] - drag[0]):.0f} a second')
            print(f'  step: median {statistics.median(gaps) * 1000:.0f} ms, longest {max(gaps) * 1000:.0f} ms')
            print('  how many: ' + ', '.join(f'{n} of {low}-{high} ms' for low, high in ((0, 20), (20, 40), (40, 60), (60, 90), (90, 115), (115, 150), (150, 500))
                                             if (n := sum(low <= g * 1000 < high for g in gaps))))
            for title, chosen in (('steps up to 60 ms', [p for p in zip(drag, drag[1:]) if p[1] - p[0] < LONG]), ('longer steps', [p for p in zip(drag, drag[1:]) if p[1] - p[0] >= LONG])):
                if not chosen:
                    continue
                silences, count, calls, others = collections.defaultdict(list), collections.Counter(), collections.Counter(), collections.Counter()
                lines = 0
                for start, end in chosen:
                    part = events[bisect.bisect_left(stamps, start):bisect.bisect_right(stamps, end)]
                    lines += len(part)
                    count.update(e[1] for e in part)
                    calls.update(e[2].split()[1] for e in part if e[2])
                    for a, b in zip(part, part[1:]):
                        if b[0] - a[0] >= SILENT:
                            silences[a[1], b[1]].append(b[0] - a[0])
                            for other, theirs in threads.items():
                                if other != thread:
                                    others.update(f'{"same" if other[0] == thread[0] else "other"} process, {e[1]}' for e in
                                                  theirs[bisect.bisect_left(theirs, a[0], key=lambda e: e[0]):bisect.bisect_right(theirs, b[0], key=lambda e: e[0])])
                n = len(chosen)
                print(f'  {title}: {n}, each with {lines / n:.0f} lines, SetWindowPos with a new size {calls["size"] / n:.1f}, place {calls["place"] / n:.1f}, neither {calls["state"] / n:.1f}')
                print('    most often: ' + ', '.join(f'{name} {c / n:.1f}' for name, c in count.most_common(8)))
                for (a, b), s in sorted(silences.items(), key=lambda x: -sum(x[1]))[:6]:
                    print(f'    silent {len(s)} times, {sum(s) / len(s) * 1000:.0f} ms, longest {max(s) * 1000:.0f}: after {a}, before {b}')
                if others:
                    print('    other threads at that time: ' + ', '.join(f'{name} {c}' for name, c in others.most_common(6)))
    for thread, drags in by_thread.items():
        print('-- all drags of a thread')
        held(threads[thread], sizes, surfaces, drags)
    print(f'drags of narrow windows: {shown}')


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for name in sys.argv[1:]:
        report(name)
