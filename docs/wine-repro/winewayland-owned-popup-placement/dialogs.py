"""Read existing 100% scale AutoCAD traces. Emit numeric geometry and roles only."""
from pathlib import Path
import re
import sys

from roles import position, row, state, trace

stamp = re.compile(r'\s*(\d+)\.(\d{3}):')
flags = re.compile(r' flags ([0-9a-f]+)')
watch = re.compile(r't=(\d+) (W\d+) (show|change) owner=(W\d+) fg=([01]) enabled=([01]) ')
gone = re.compile(r't=(\d+) (W\d+) absent')


def kind(box):
    x, y, right, bottom = box
    w, h = right - x, bottom - y
    if 800 <= w <= 1500 and 22 <= h <= 42:
        return 'strip'
    if 540 <= w <= 1050 and 360 <= h <= 800:
        return 'dialog'
    return None


def analyze(samples, lines):
    # The observer's aliases and epoch are independent of the driver trace.
    visible = {}
    count = 0
    for line in samples:
        line = line.strip()
        m = row.fullmatch(line)
        if line.startswith('watch_events=') and re.fullmatch(r'watch_events=\d+ capped=[01]', line):
            print(line)
        if m:
            box = tuple(map(int, m.groups()))
            tag = kind(box)
            style = int(line.split('style=')[1][:8], 16)
            if 'owner=W0 ' in line and box[2]-box[0] >= 1200 and box[3]-box[1] >= 800:
                tag = 'root'
            elif not tag and style & 0x00c00000 == 0x00c00000 and 'fg=1 ' in line:
                tag = 'framed'
            if not tag:
                continue
            t, alias, action, owner, fg, enabled = watch.match(line).groups()
            visible[alias] = tag
            event = f'{tag} {action} owner={owner} fg={fg} enabled={enabled} y={box[1]} size={box[2]-box[0]}x{box[3]-box[1]}'
        elif (m := gone.fullmatch(line)) and m[2] in visible:
            t, alias = m.groups()
            event = visible.pop(alias) + ' absent'
        else:
            continue
        if count < 65:
            print(f'watch_ms={t} {alias} {event}')
        count += 1
    print(f'watch_matches={count} omitted={max(0,count-65)}')

    locations, names, previous = {}, {}, {}
    start = None
    changes = tops = 0
    for line in lines:
        if not (m := trace.match(line)):
            continue
        pid, fn, data = m.groups()
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            box = tuple(map(int, p.groups()[1:]))
            f = flags.search(data)
            locations[pid, p[1]] = box, f[1] if f else '?'
            continue
        if fn not in ('wayland_surface_update_state_toplevel', 'wayland_win_data_update_wayland_state'):
            continue
        if not (s := state.match(data)) or not (ts := stamp.match(line)):
            continue
        key = pid, s[1]
        if key not in locations:
            continue
        box, swp = locations[key]
        tag = kind(box)
        if not tag:
            previous.pop(key, None)
            continue
        role = 'top' if s[2] == 'window_state=' else 'sub'
        old = previous.get(key)
        if old == (tag, role, box[1]):
            continue
        previous[key] = tag, role, box[1]
        alias = names.setdefault(key, len(names)+1)
        tick = int(ts[1])*1000 + int(ts[2])
        if start is None:
            start = tick
        prior = old[1] if old and old[0] == tag else '?'
        tops += tag == 'strip' and role == 'top' and prior != 'top'
        if changes < 40:
            print(f'driver_ms={(tick-start)%2**32} D{alias} {tag} {prior}->{role} win_y={box[1]} size={box[2]-box[0]}x{box[3]-box[1]} flags={swp}')
        changes += 1
    print(f'role_events={changes} strip_top_entries={tops} omitted={max(0,changes-40)}')


if __name__ == '__main__':
    folder = Path(sys.argv[1])
    logs = list(folder.glob('autocad-*.log'))
    if len(logs) != 1:
        raise SystemExit('Expected one AutoCAD log.')
    with (folder/'windows.txt').open(errors='replace') as samples, logs[0].open(errors='replace') as lines:
        analyze(samples, lines)
