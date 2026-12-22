"""Aggregate two left Shift pairs without exporting titles, keys or coordinates."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from panel import prefix
from roles import position


def gaps(times):
    intervals = sorted(b-a for a,b in zip(times, times[1:]) if b >= a)
    if not intervals:
        return '-'
    return f'{intervals[(95*len(intervals)-1)//100]}/{intervals[-1]}'


def summarize(lines):
    marks = 0
    start = None
    for line in lines:
        if not (m := prefix.match(line)):
            continue
        pid, _, channel, fn, data = m.groups()
        if fn == 'keyboard_handle_key' and re.search(r' key=42 scan=\w+ state=(?:0x)?1\b', data):
            marks += 1
            now = round(float(line.split(':', 1)[0])*1000)
            if start is None:
                start, owner = now, pid
                motion, changes = [], defaultdict(list)
                previous, counts = {}, Counter()
                continue
            if pid != owner or now <= start:
                raise ValueError('Invalid marker pair')
            span = now-start
            busy = max(changes.values(), key=len, default=[])
            print(f'pair={marks//2} ms={span} motion={len(motion)} motion_per_s={1000*len(motion)/span:.1f} '
                  f'motion_gap_p95/max_ms={gaps(motion)} pos={counts["pos"]} small={counts["small"]} '
                  f'small_changed={sum(map(len, changes.values()))} busiest_changed={len(busy)} '
                  f'busiest_gap_p95/max_ms={gaps(busy)} small_shm={counts["shm"]} destroy={counts["destroy"]}')
            start = None
        elif start is not None and pid == owner and channel == 'waylanddrv':
            if fn == 'pointer_handle_motion_internal':
                motion.append(round(float(line.split(':', 1)[0])*1000))
            elif fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
                counts['pos'] += 1
                rect = x,y,r,b = tuple(map(int,p.groups()[1:]))
                if 0 < r-x <= 800 and 0 < b-y <= 160:
                    counts['small'] += 1
                    if p[1] in previous and previous[p[1]] != rect:
                        changes[p[1]].append(round(float(line.split(':', 1)[0])*1000))
                previous[p[1]] = rect
            elif fn == 'WAYLAND_DestroyWindow':
                counts['destroy'] += 1
                previous.pop(data.strip(), None)
            elif p := re.search(r' shm_buffer=\S+ \((\d+)x(\d+)\)', data):
                counts['shm'] += 0 < int(p[1]) <= 800 and 0 < int(p[2]) <= 160
    print(f'marks={marks} pairs={marks//2}')
    return marks == 4


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        if not summarize(lines):
            sys.exit('Expected four left Shift taps. Check markers before comparing.')
