#!/usr/bin/env python3
"""Windows that the compositor places, and what lies on them. AI-assisted (Claude), original code; LGPL-2.1-or-later.

   place-report.py LOG_DIRECTORY...

For runs of l4.sh with L4_TRACE=windows. A window of its own (xdg_toplevel) is put where the compositor likes,
whatever the program asked for. A part of another window (subsurface) keeps its distance to that one. So a menu
goes to the wrong place if the small window that it belongs to is a window of its own.
Why it is one of its own is only told by a build with patches/debug/place-and-layer-trace, such as step11-trace.
Printed are sizes, positions, styles and times, no titles.
"""
import collections
import pathlib
import re
import sys

LINE = re.compile(r'^(\d+\.\d+):([0-9a-f]{4,8}):([0-9a-f]{4,8}):trace:waylanddrv:(\S+)\s?(.*)$')
RECT = re.compile(r'window \((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')
RECTS = re.compile(r'rects=\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')


def report(directory):
    directory = pathlib.Path(directory)
    logs = [directory] if directory.is_file() else sorted([*directory.glob('inventor-*.log'), *directory.glob('autocad-*.log')], key=lambda p: p.stat().st_size) or sorted(directory.glob('log'))
    print(f'== {directory.name}')
    first, rects, styles, flags, kind = None, {}, {}, {}, {}
    # Each time a window becomes one of its own is an entry, with what lies on it until it is destroyed or becomes something else.
    # on: the windows that lie on one now, link: the ones that a window lies on now. An old entry isn't changed anymore.
    own, on, link, screen = {}, collections.defaultdict(dict), {}, 0

    def moved(hwnd):
        if hwnd in link:
            link[hwnd][hwnd] = link[hwnd][hwnd][0], rects[hwnd]

    last, reasons, traced = {}, {}, False       # last: the window that a thread has just changed
    lines = 0
    # with AutoCAD the start of Wine is in inventor-*.log, the program is in the larger one
    for path in logs[-1:]:
        for line in path.open(errors='replace'):
            if not (match := LINE.match(line.rstrip('\n'))):
                continue
            lines += 1
            now, pid, tid, function, text = float(match[1]), match[2], match[3], match[4], match[5]
            first = now if first is None else first
            now -= first
            if text.startswith('managed-reason '):
                traced = True
                words = dict(word.split('=', 1) for word in text.split()[1:] if '=' in word)
                hwnd = pid, words['hwnd']
                rects[hwnd] = tuple(map(int, RECTS.search(text).groups()))
                styles[hwnd], flags[hwnd] = words['style'], words['flags']
                reasons[hwnd] = (f"managed={words['managed']} reason={words['reason']} ex_style={words['ex_style']} owner={'yes' if words['owner'] != '(nil)' else 'no'} "
                                 f"active={'itself' if words['active'] == words['hwnd'] else 'none' if words['active'] == '(nil)' else 'another'}")
                if kind.get(hwnd) == 'own' and own[hwnd][-1][4] is None:
                    own[hwnd][-1][4] = reasons[hwnd]
                moved(hwnd)
            elif function == 'WAYLAND_WindowPosChanged' and (rect := RECT.search(text)):
                hwnd = pid, text.split()[1]
                rects[hwnd] = tuple(map(int, rect.groups()))
                flags[hwnd] = text.rsplit('flags ', 1)[-1]
                left, top, right, bottom = rects[hwnd]
                screen = max(screen, (right - left) * (bottom - top))
                last[pid, tid] = hwnd
                moved(hwnd)
            elif function == 'wayland_win_data_get_config' and (style := re.search(r'style=(\S+)', text)) and (pid, tid) in last:
                styles[last[pid, tid]] = style[1]
            elif function == 'wayland_surface_update_state_toplevel':
                hwnd = pid, text.split()[0].removeprefix('hwnd=')
                if kind.get(hwnd) != 'own' and hwnd in rects:
                    own.setdefault(hwnd, []).append([now, rects[hwnd], styles.get(hwnd, '?'), flags[hwnd], reasons.get(hwnd), on[hwnd]])
                    link.pop(hwnd, None)
                kind[hwnd] = 'own'
            elif part := re.match(r'hwnd=(\S+) subsurface owner=(\S+)', text):
                hwnd, owner = (pid, part[1]), (pid, part[2])
                if kind.get(hwnd) == 'own':
                    on.pop(hwnd, None)      # what lies on it has to be told again
                kind[hwnd] = 'part'
                if hwnd in rects and link.get(hwnd) is not on[owner]:
                    link[hwnd] = on[owner]
                    link[hwnd].setdefault(hwnd, (now, rects[hwnd]))
            elif function == 'WAYLAND_DestroyWindow':
                # the handle may be given to another window
                hwnd = pid, text.strip()
                for known in (kind, rects, styles, flags, reasons, on, link):
                    known.pop(hwnd, None)
    if not lines:
        print('no trace of the windows in it, was it run with L4_TRACE=windows?')
        return
    small = 0
    for hwnd, times in own.items():
        for now, (left, top, right, bottom), style, how, reason, children in times:
            if (right - left) * (bottom - top) * 4 > screen:
                continue
            small += 1
            print(f'{now:7.1f} s  own window {right - left}x{bottom - top} at {left},{top}  style {style} flags {how}  on it: {len(children)}')
            if reason:
                print(f'               {reason}')
                if reason.startswith('managed=0'):
                    print('               not placed on purpose, the driver found no window that it could lie on')
            for when, (l, t, r, b) in list(children.values())[:4]:
                print(f'{when:7.1f} s      part {r - l}x{b - t} at {l},{t}')
    if not traced:
        print('no reasons in it, they need the build step11-trace')
    print(f'windows of their own: {sum(map(len, own.values()))}, smaller than a quarter of the largest: {small}')


if len(sys.argv) < 2:
    sys.exit(__doc__)
for argument in sys.argv[1:]:
    report(argument)
