"""Estimate shutdown intervals from saved trial logs. Never print raw lines."""
from pathlib import Path
import re
import sys

from roles import position, trace

stamp = re.compile(r'\s*(\d+)\.(\d{3}):([a-f0-9]+):')
destroy = re.compile(r'(0x[a-f0-9]+)\b')


def report(folder):
    logs = list(folder.glob('autocad-*.log'))
    launcher = folder / 'launcher.txt'
    watch = folder / 'windows.txt'
    if len(logs) != 1 or not launcher.exists() or not watch.exists():
        print('missing_or_ambiguous_logs=1')
        return
    log = logs[0]
    last = last_driver = root_destroy = None
    roots = set()
    gaps = []
    with log.open(errors='replace') as lines:
        for line in lines:
            if not (s := stamp.match(line)):
                continue
            tick = int(s[1])*1000 + int(s[2])
            last = tick
            if not (m := trace.match(line)):
                continue
            pid, fn, data = m.groups()
            if last_driver is not None and tick-last_driver >= 5000:
                gaps.append((tick, tick-last_driver))
            last_driver = tick
            if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
                x, y, right, bottom = map(int, p.groups()[1:])
                if right-x == 1920 and bottom-y == 1040:
                    roots.add((pid, p[1]))
            if fn == 'WAYLAND_DestroyWindow' and (p := destroy.match(data)) and (pid, p[1]) in roots:
                root_destroy = tick
                roots.remove((pid, p[1]))
    def lag(tick):
        return last - tick if tick is not None and last is not None else '?'
    print('watch_to_launcher_write_s=%.1f log_to_launcher_write_s=%.1f' %
          (launcher.stat().st_mtime-watch.stat().st_mtime, launcher.stat().st_mtime-log.stat().st_mtime))
    print(f'root_sized_destroy_to_last_ms={lag(root_destroy)} last_driver_to_last_ms={lag(last_driver)}')
    for end, length in gaps[-3:]:
        print(f'driver_gap_ms={length} end_before_last_ms={lag(end)}')


for index, path in enumerate(sys.argv[1:], 1):
    print(f'run={index}')
    report(Path(path))
