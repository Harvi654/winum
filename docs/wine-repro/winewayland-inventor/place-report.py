#!/usr/bin/env python3
"""Windows that the compositor places, and what lies on them. AI-assisted (Claude), original code; LGPL-2.1-or-later.

   place-report.py LOG_DIRECTORY...

For runs of l4.sh with L4_TRACE=windows. A window of its own (xdg_toplevel) is put where the compositor likes,
whatever the program asked for. A part of another window (subsurface) keeps its distance to that one. So a menu
goes to the wrong place if the small window that it belongs to is a window of its own.
Printed are sizes, positions, styles and times, no titles.
"""
import collections
import pathlib
import re
import sys

LINE = re.compile(r'^(\d+\.\d+):([0-9a-f]{4,8}):[0-9a-f]{4,8}:trace:waylanddrv:(\S+)\s?(.*)$')
RECT = re.compile(r'window \((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')


def report(directory):
    directory = pathlib.Path(directory)
    logs = [directory] if directory.is_file() else sorted([*directory.glob('inventor-*.log'), *directory.glob('autocad-*.log')], key=lambda p: p.stat().st_size) or sorted(directory.glob('log'))
    print(f'== {directory.name}')
    first, rects, styles, flags, kind = None, {}, {}, {}, {}
    own, parts, screen = {}, collections.defaultdict(dict), 0
    lines = 0
    # with AutoCAD the start of Wine is in inventor-*.log, the program is in the larger one
    for path in logs[-1:]:
        for line in path.open(errors='replace'):
            if not (match := LINE.match(line.rstrip('\n'))):
                continue
            lines += 1
            now, pid, function, text = float(match[1]), match[2], match[3], match[4]
            first = now if first is None else first
            now -= first
            if function == 'WAYLAND_WindowPosChanged' and (rect := RECT.search(text)):
                hwnd = pid, text.split()[1]
                rects[hwnd] = tuple(map(int, rect.groups()))
                flags[hwnd] = text.rsplit('flags ', 1)[-1]
                left, top, right, bottom = rects[hwnd]
                screen = max(screen, (right - left) * (bottom - top))
                last = hwnd
            elif function == 'wayland_win_data_get_config' and (style := re.search(r'style=(\S+)', text)) and rects:
                styles[last] = style[1]
            elif function == 'wayland_surface_update_state_toplevel':
                hwnd = pid, text.split()[0].removeprefix('hwnd=')
                if kind.get(hwnd) != 'own' and hwnd in rects:
                    own.setdefault(hwnd, []).append((now, rects[hwnd], styles.get(hwnd, '?'), flags[hwnd]))
                kind[hwnd] = 'own'
            elif part := re.match(r'hwnd=(\S+) subsurface owner=(\S+)', text):
                hwnd, owner = (pid, part[1]), (pid, part[2])
                kind[hwnd] = 'part'
                if hwnd in rects:
                    parts[owner].setdefault(hwnd, (now, rects[hwnd]))
            elif function == 'WAYLAND_DestroyWindow':
                kind.pop((pid, text.strip()), None)
    if not lines:
        print('no trace of the windows in it, was it run with L4_TRACE=windows?')
        return
    small = 0
    for hwnd, times in own.items():
        for now, (left, top, right, bottom), style, how in times:
            if (right - left) * (bottom - top) * 4 > screen:
                continue
            small += 1
            print(f'{now:7.1f} s  own window {right - left}x{bottom - top} at {left},{top}  style {style} flags {how}  on it: {len(parts[hwnd])}')
            for when, (l, t, r, b) in list(parts[hwnd].values())[:4]:
                print(f'{when:7.1f} s      part {r - l}x{b - t} at {l},{t}')
    print(f'windows of their own: {sum(map(len, own.values()))}, smaller than a quarter of the largest: {small}')


if len(sys.argv) < 2:
    sys.exit(__doc__)
for argument in sys.argv[1:]:
    report(argument)
