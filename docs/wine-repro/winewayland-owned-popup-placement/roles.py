"""Summarize geometry matches only. Neither input text nor titles are emitted."""
from collections import defaultdict, Counter
import re
import sys

rect = r'(-?\d+),(-?\d+),(-?\d+),(-?\d+)'
row = re.compile(r't=\d+ W\d+ (?:show|change) owner=W\d+ fg=[01] enabled=[01] '
                 r'style=[a-f0-9]{8}/[a-f0-9]{8} rect=' + rect)
status = re.compile(r't=\d+ W\d+ absent|watch_events=\d+ capped=[01]|acad_count=\d+ need=1')
trace = re.compile(r'\s*\d+\.\d+:([a-f0-9]+):[a-f0-9]+:trace:waylanddrv:(\w+) (.*)')
position = re.compile(r'hwnd (0x[a-f0-9]+) new_rects \{ window \((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')
state = re.compile(r'hwnd=(0x[a-f0-9]+) (window_state=|subsurface owner=)')


def summarize(observations, lines):
    locations = {}
    matches = defaultdict(set)
    drivers = Counter()
    for line in lines:
        if ':loaddll:' in line:
            for driver in ('winewayland.drv', 'winex11.drv'):
                if driver in line:
                    drivers[driver] += 1
        if not (m := trace.match(line)):
            continue
        pid, fn, data = m.groups()
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            locations[pid, p[1]] = p.groups()[1:]
        elif fn in ('wayland_surface_update_state_toplevel', 'wayland_win_data_update_wayland_state'):
            if (s := state.match(data)) and (box := locations.get((pid, s[1]))):
                matches[box].add((pid, s[1], 'top' if s[2] == 'window_state=' else 'sub'))
    print('wayland=%d x11=%d' % (drivers['winewayland.drv'], drivers['winex11.drv']))
    seen = set()
    for raw in observations:
        line = raw.strip()
        if status.fullmatch(line):
            print(line)
        elif m := row.fullmatch(line):
            key = line.split(' ', 1)[1]
            if key in seen:
                continue
            seen.add(key)
            hits = matches[m.groups()]
            roles = ','.join(sorted({h[2] for h in hits})) or '?'
            print(line, 'rect_roles=' + roles, 'matches=%d' % len({h[:2] for h in hits}))


if __name__ == '__main__':
    with open(sys.argv[1], errors='replace') as obs, open(sys.argv[2], errors='replace') as log:
        summarize(obs, log)
