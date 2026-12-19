"""Read existing 100 percent scale popup trial logs. Print numeric events only."""
from collections import defaultdict
from pathlib import Path
import re
import sys

from roles import position, row, trace

relative = re.compile(r'hwnd=(0x[0-9a-f]+) rect=\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')
owner = re.compile(r'hwnd=(0x[0-9a-f]+) subsurface owner=(0x[0-9a-f]+)')
stamp = re.compile(r'\s*(\d+)\.(\d{3}):')


def analyze(samples, lines):
    targets = set()
    for line in samples:
        if (m := row.fullmatch(line.strip())) and 'style=96000000/08080080' in line:
            box = tuple(map(int, m.groups()))
            if box[2] - box[0] == 320:
                targets.add(box)
    rects, parents = {}, {}
    streams = defaultdict(list)
    matched = set()
    for line in lines:
        if not (m := trace.match(line)):
            continue
        pid, fn, data = m.groups()
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            key = pid, p[1]
            box = tuple(map(int, p.groups()[1:]))
            rects[key] = box
            if box[2] - box[0] != 320:
                continue
            if box in targets:
                matched.add(key)
            flags = re.search(r' flags ([0-9a-f]+)', data)
            value = ('pos', box, int(flags[1], 16) if flags else None)
        elif fn == 'wayland_win_data_update_wayland_state' and (p := owner.match(data)):
            key = pid, p[1]
            parents[key] = (pid, p[2])
            continue
        elif fn == 'wayland_surface_reconfigure_subsurface' and (p := relative.match(data)):
            key = pid, p[1]
            box = tuple(map(int, p.groups()[1:]))
            if box[2] - box[0] != 320:
                continue
            value = ('send', box, None)
        else:
            continue
        s = stamp.match(line)
        if s:
            streams[key].append((int(s[1])*1000 + int(s[2]), value, rects.get(parents.get(key))))
    print(f'sampled_rects={len(targets)} matched_windows={len(matched)}')
    for num, key in enumerate(sorted(matched), 1):
        events = streams[key]
        start = events[0][0]
        last = {}
        pending = None
        shown = 0
        for tick, (kind, box, flags), parent in events:
            if kind == 'pos':
                if last.get(kind) == box:
                    continue
                pending = tick
                gap = box[3] - parent[1] if parent else '?'
                detail = f'win_y={box[1]} bottom_minus_owner_top={gap} flags={hex(flags) if flags is not None else "?"}'
            else:
                if last.get(kind) == box and pending is None:
                    continue
                delay = (tick - pending) % 2**32 if pending is not None else '?'
                detail = f'send_y={box[1]} relative_bottom={box[3]} since_pos_ms={delay}'
                pending = None
            last[kind] = box
            if shown < 12:
                print(f'P{num} +{(tick-start)%2**32}ms h={box[3]-box[1]} {detail}')
            shown += 1
        print(f'P{num} unsent_at_end={int(pending is not None)} omitted={max(0, shown-12)}')


def main(folder):
    logs = list(folder.glob('autocad-*.log'))
    if len(logs) != 1:
        raise SystemExit('Expected one autocad log per trial.')
    with (folder/'windows.txt').open(errors='replace') as samples, logs[0].open(errors='replace') as lines:
        analyze(samples, lines)
    # File times only bound the interval between writes, not the exit duration.
    launcher = folder/'launcher.txt'
    if launcher.exists():
        print('launcher_minus_log_s=%.1f' % (launcher.stat().st_mtime - logs[0].stat().st_mtime))


if __name__ == '__main__':
    for i, folder in enumerate(sys.argv[1:], 1):
        print(f'run={i}')
        main(Path(folder))
