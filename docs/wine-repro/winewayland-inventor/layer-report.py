#!/usr/bin/env python3
"""What a program does with its narrow layered windows. AI-assisted (Claude), original code; LGPL-2.1-or-later.

   layer-report.py LOG_DIRECTORY...

For runs of l4.sh with L4_TRACE=layers. A window is listed if it is layered, has a width or height of at most 24
at some time and a length of at least 100 at some time. Each line is one call; equal ones in a row are counted.
Printed are sizes, positions, flags and times, no names and no titles.

A build with patches/debug/place-and-layer-trace, such as step11-trace, tells what the program gave to UpdateLayeredWindow() and
what it returned. Without it only the resulting size of the window is known, and not if the program gave one.
"""
import collections
import pathlib
import re
import sys

LINE = re.compile(r'^\s*(\d+\.\d+):([0-9a-f]{4,8}):([0-9a-f]{4,8}):trace:win:(\S+)\s?(.*)$')
CREATE = re.compile(r'ex_style (\S+), .*, style (\S+), x (-?\d+), y (-?\d+), cx (-?\d+), cy (-?\d+), parent')
RECT = r'\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)'
CALL = re.compile(r'ulw-call window (?P<hwnd>\S+) size_present (?P<size>\d) requested (?P<requested>\S+) position_present (?P<position>\d) source_dc_present (?P<source>\d) '
                  r'source_is_window (?P<is_window>\d) bitmap (?P<bitmap>\S+) source_point (?P<point>\S+) dirty_present (?P<has_dirty>\d) dirty (?P<dirty>.*?) '
                  r'flags (?P<flags>\S+) alpha (?P<alpha>\d+) previous (?P<previous>.*?) resulting (?P<resulting>.*)$')
FLAGS = {0x1: 'nosize', 0x2: 'nomove', 0x40: 'SHOW', 0x80: 'HIDE'}
LIMIT = 40
UNKNOWN = 'size given or not: unknown'


def report(directory):
    directory = pathlib.Path(directory)
    logs = [directory] if directory.is_file() else sorted([*directory.glob('inventor-*.log'), *directory.glob('autocad-*.log')], key=lambda p: p.stat().st_size)
    print(f'== {directory.name}')
    calls, sizes, layered, pending = collections.defaultdict(list), collections.defaultdict(set), set(), {}
    returns = collections.defaultdict(list)     # of each thread, the calls that haven't returned: one can come within another
    first, lines, traced = None, 0, 0

    def add(hwnd, now, text, size=None):
        if size:
            sizes[hwnd].add(size)
        if calls[hwnd] and calls[hwnd][-1][1] == text:
            calls[hwnd][-1][2] += 1
        else:
            calls[hwnd].append([now, text, 1])

    for path in logs[-1:]:
        for line in path.open(errors='replace'):
            if not (match := LINE.match(line)):
                continue
            lines += 1
            now, pid, tid, function, text = float(match[1]), match[2], match[3], match[4], match[5]
            first = now if first is None else first
            now -= first
            if function == 'NtUserCreateWindowEx' and (create := CREATE.search(text)):
                pending[tid] = create.groups()
            elif function == 'NtUserCreateWindowEx' and (created := re.match(r'(?:created window|hwnd) (0x[0-9a-f]+)', text)) and tid in pending:
                ex_style, style, x, y, cx, cy = pending.pop(tid)
                hwnd = pid, created[1]
                calls.pop(hwnd, None)
                sizes.pop(hwnd, None)
                layered.discard(hwnd)
                if int(ex_style, 16) & 0x80000:
                    layered.add(hwnd)
                visible = 'visible' if int(style, 16) & 0x10000000 else 'hidden'
                add(hwnd, now, f'created {cx}x{cy} at {x},{y} {visible} style {style} ex_style {ex_style}', (int(cx), int(cy)))
            elif function in ('NtUserSetWindowPos', 'NtUserEndDeferWindowPosEx') and (move := re.match(r'hwnd (\S+), after \S+, (-?\d+),(-?\d+) \((-?\d+)x(-?\d+)\), flags (\S+)', text)):
                hwnd, x, y, cx, cy, flags = move[1], *map(int, move.groups()[1:5]), int(move[6], 16)
                names = ' '.join(name for bit, name in FLAGS.items() if flags & bit)
                size = '' if flags & 1 else f' {cx}x{cy}'
                place = '' if flags & 2 else f' to {x},{y}'
                add((pid, hwnd), now, f'SetWindowPos{size}{place} {names}'.rstrip(), None if flags & 1 else (cx, cy))
            elif function == 'NtUserUpdateLayeredWindow' and (call := CALL.match(text)):
                traced += 1
                hwnd = pid, call['hwnd']
                if calls[hwnd] and calls[hwnd][-1][1].endswith(UNKNOWN):     # the line of an ordinary build for the same call
                    calls[hwnd][-1][2] -= 1
                    if not calls[hwnd][-1][2]:
                        calls[hwnd].pop()
                left, top, right, bottom = map(int, re.match(RECT, call['resulting']).groups())
                layered.add(hwnd)
                given = call['requested'] if call['size'] == '1' else 'none'
                dirty = call['dirty'] if call['has_dirty'] == '1' else 'none'
                picture = f"bitmap {call['bitmap']} from {call['point']}" if call['source'] == '1' else 'none'
                if call['is_window'] == '1':
                    picture += ', the DC of a window'
                returns[pid, tid].append((hwnd, f"UpdateLayeredWindow, size given {given}, place given {'yes' if call['position'] == '1' else 'no'}, picture {picture}, dirty {dirty}, "
                                           f"flags {call['flags']} alpha {call['alpha']}, window {right - left}x{bottom - top} at {left},{top}"))
                sizes[hwnd].add((right - left, bottom - top))
            elif function == 'NtUserUpdateLayeredWindow' and (result := re.match(r'ulw-return window (\S+) return_value (\d+)', text)):
                hwnd, open_calls = (pid, result[1]), returns[pid, tid]
                if hwnd not in [entry[0] for entry in open_calls]:
                    add(hwnd, now, f'UpdateLayeredWindow, the call was refused, returned {result[2]}')
                    continue
                while open_calls[-1][0] != hwnd:        # left by an exception
                    inner, called = open_calls.pop()
                    add(inner, now, f'{called}, NOT RETURNED')
                add(hwnd, now, f'{open_calls.pop()[1]}, returned {result[2]}')
            elif function == 'NtUserUpdateLayeredWindow' and (update := re.match(r'window (\S+) new_rects { window ' + RECT, text)):
                if returns[pid, tid] and returns[pid, tid][-1][0] == (pid, update[1]):
                    continue
                left, top, right, bottom = map(int, update.groups()[1:])
                layered.add((pid, update[1]))
                add((pid, update[1]), now, f'UpdateLayeredWindow, window {right - left}x{bottom - top} at {left},{top}, {UNKNOWN}', (right - left, bottom - top))
            elif function == 'NtUserSetLayeredWindowAttributes' and (attributes := re.match(r'\((0x[0-9a-f]+),RGB\(\S+\),(\d+),(\S+)\)', text)):
                layered.add((pid, attributes[1]))
                add((pid, attributes[1]), now, f'SetLayeredWindowAttributes alpha {attributes[2]} flags {attributes[3]}')
            elif function == 'show_window' and (shown := re.match(r'hwnd=?\s*(\S+?), cmd=?\s*(-?\d+)', text)):
                add((pid, shown[1]), now, f'ShowWindow {shown[2]}')
    for open_calls in returns.values():
        for hwnd, called in open_calls:
            add(hwnd, now, f'{called}, NOT RETURNED')
    if not lines:
        print('no trace of the windows in it, was it run with L4_TRACE=layers?')
        return
    found = 0
    for hwnd, events in calls.items():
        if hwnd not in layered or not any(min(size) <= 24 for size in sizes[hwnd]) or not any(max(size) >= 100 for size in sizes[hwnd]):
            continue
        found += 1
        if found > 12:
            continue
        print(f'-- window {found}')
        shown = events if len(events) <= LIMIT else events[:LIMIT // 2] + [[events[LIMIT // 2][0], f'... {len(events) - LIMIT} more', 1]] + events[-LIMIT // 2:]
        for now, text, count in shown:
            print(f'{now:7.2f} {text}' + (f'  ({count} times)' if count > 1 else ''))
    if not traced:
        print('the calls themselves are not in it, they need the build step11-trace')
    print(f'narrow layered windows: {found}, all layered ones: {len(layered)}, lines of the trace: {lines}')


if len(sys.argv) < 2:
    sys.exit(__doc__)
for argument in sys.argv[1:]:
    report(argument)
