#!/usr/bin/env python3
"""Windows that were shown in two ways, and pauses under a moving mouse. AI-assisted (Claude), LGPL-2.1-or-later.

   window-report.py LOG_DIRECTORY...

For runs of l4.sh with L4_TRACE=windows. "Two ways": the Wayland driver first made a window of its own, which the
compositor places, and then a part of another window, or the other way round. A pause: the mouse moved on for at
least 0.2 s while no other thread of that process did anything with a window. Sizing: how often the program asked
to be moved or sized with the mouse, and the last size the compositor gave a window next to the size the window has.
Prints sizes, times and counts only.
"""
import collections
import pathlib
import re
import sys

LINE = re.compile(r'^(\d+)\.(\d+):([0-9a-f]{4,8}):([0-9a-f]{4,8}):trace:(waylanddrv|cursor):(\S+)\s?(.*)$')
RECT = re.compile(r'window \((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')


def report(directory):
    logs = sorted(pathlib.Path(directory).glob('inventor-*.log')) or sorted(pathlib.Path(directory).glob('log'))
    print(f'== {pathlib.Path(directory).name}')
    if not logs:
        print('no log')
        return
    first, now = None, 0
    rects, current = {}, {}
    roles = collections.defaultdict(list)
    motion, busy = collections.defaultdict(list), {}
    pauses, moves = [], 0
    commands, configured, states, flags = collections.Counter(), {}, collections.Counter(), {}
    with open(logs[-1], errors='replace') as log:
        for line in log:
            if not (match := LINE.match(line.rstrip('\n'))):
                continue
            seconds, fraction, pid, tid, channel, function, text = match.groups()
            now = int(seconds) + int(fraction) / 10 ** len(fraction)
            first = now if first is None else first
            now -= first
            if function == 'pointer_handle_motion_internal':
                moves += 1
                motion[pid].append(now)
                continue
            if channel == 'cursor' or function.startswith(('pointer_', 'keyboard_', 'wl_', 'relative_')):
                continue
            # the first sign of life after a pause
            since = [t for t in motion[pid] if t > busy.get(pid, now)]
            if len(since) >= 5 and since[-1] - since[0] >= 0.2:
                pauses.append((since[-1] - since[0], since[0], len(since), function))
            motion[pid].clear()
            busy[pid] = now
            if function == 'WAYLAND_SysCommand' and (command := re.match(r'cmd=([0-9a-f]+)', text)):
                commands[{'f000': 'size', 'f010': 'move'}.get(command[1], 'other')] += 1
            elif function == 'xdg_toplevel_handle_configure' and (size := re.match(r'hwnd=(\S+) (-?\d+)x(-?\d+),(\S+)', text)):
                states[size[4]] += 1
                if int(size[2]) > 0:
                    configured[pid, size[1]] = (now, int(size[2]), int(size[3]), size[4])
            if function == 'WAYLAND_WindowPosChanged' and (hwnd := re.match(r'hwnd (\S+)', text)):
                current[pid, tid] = (pid, hwnd[1])
                if rect := RECT.search(text):
                    left, top, right, bottom = map(int, rect.groups())
                    rects[pid, hwnd[1]] = (right - left, bottom - top)
                if value := re.search(r'flags ([0-9a-f]+)$', text):
                    flags[pid, hwnd[1]] = value[1]
            elif function in ('wayland_surface_make_toplevel', 'wayland_surface_make_subsurface'):
                if window := current.get((pid, tid)):
                    role = 'own' if function.endswith('toplevel') else 'part'
                    if not roles[window] or roles[window][-1][1] != role:
                        roles[window].append((now, role, rects.get(window), flags.get(window)))
    print(f'windows={len(roles)} mouse moves={moves} seconds={now:.0f}')
    both = [r for r in roles.values() if len(r) > 1]
    print(f'windows shown in two ways={len(both)}')
    for history in both[:16]:
        print('  ' + ' -> '.join(f'{t:.2f}s {role} {size[0]}x{size[1]} flags {flag}' if size else f'{t:.2f}s {role}' for t, role, size, flag in history[:6]))
    thin = [r for r in roles.values() if r[0][1] == 'own' and r[0][2] and 0 < min(r[0][2]) <= 40 < max(r[0][2])]
    print(f'narrow windows of their own={len(thin)}')
    for history in thin[:12]:
        print(f'  {history[0][0]:.2f}s {history[0][2][0]}x{history[0][2][1]}')
    print('mouse commands: ' + (' '.join(f'{k}={v}' for k, v in sorted(commands.items())) or 'none'))
    print('configure states: ' + (' '.join(f'{k}={v}' for k, v in sorted(states.items())) or 'none'))
    for window, (when, width, height, state) in sorted(configured.items(), key=lambda item: -item[1][1])[:4]:
        size = rects.get(window)
        print(f'  {when:.2f}s compositor {width}x{height} state {state}, window at the end ' + (f'{size[0]}x{size[1]}' if size else 'unknown'))
    print(f'pauses={len(pauses)}')
    for length, start, count, function in sorted(pauses, reverse=True)[:12]:
        print(f'  {length:.2f} s from {start:.2f}s, {count} moves, then {function}')


if len(sys.argv) < 2:
    sys.exit(__doc__)
for path in sys.argv[1:]:
    report(path)
