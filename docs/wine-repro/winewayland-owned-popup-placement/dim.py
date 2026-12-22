"""Aggregate two left Shift pairs without exporting titles, keys or coordinates."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import argparse
import re

from panel import prefix
from roles import position


def gaps(times):
    intervals = sorted(b-a for a,b in zip(times, times[1:]) if b >= a)
    if not intervals:
        return '-'
    return f'{intervals[(95*len(intervals)-1)//100]}/{intervals[-1]}'


def summarize(lines, intervals=False):
    marks = 0
    start = None
    for line in lines:
        if not (m := prefix.match(line)):
            continue
        pid, _, channel, fn, data = m.groups()
        if channel == 'key' and fn == 'keyboard_handle_key' and (
                key := re.search(r' key=(\d+) scan=\w+ state=(?:0x)?1\b', data)):
            if key[1] != '42':
                if start is not None and pid == owner:
                    counts['esc' if key[1] == '1' else 'other'] += 1
                continue
            marks += 1
            now = round(float(line.split(':', 1)[0])*1000)
            if start is None:
                start, owner = now, pid
                motion, changes = [], defaultdict(list)
                previous, counts = {}, Counter()
                continue
            if pid != owner or now < start:
                raise ValueError('Invalid marker pair')
            span = now-start
            busy = max(changes.values(), key=len, default=[])
            label = f'interval={marks-1}-{marks}' if intervals else f'pair={marks//2}'
            speed = f'{1000*len(motion)/span:.1f}' if span and motion else '-'
            rate = f'{1000*counts["shm"]/span:.1f}' if span else '-'
            print(f'{label} ms={span} motion={len(motion) or "-"} motion_per_s={speed} '
                  f'motion_gap_p95/max_ms={gaps(motion)} pos={counts["pos"]} small={counts["small"]} '
                  f'small_changed={sum(map(len, changes.values()))} busiest_changed={len(busy)} '
                  f'busiest_gap_p95/max_ms={gaps(busy)} small_shm={counts["shm"]} shm_per_s={rate} destroy={counts["destroy"]} '
                  f'esc={counts["esc"]} other_down={counts["other"]}')
            if intervals:
                start = now
                motion.clear()
                changes.clear()
                previous.clear()
                counts.clear()
                continue
            start = None
        elif start is not None and pid == owner and channel in ('cursor', 'waylanddrv'):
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
    if intervals:
        print(f'marks={marks} intervals={max(0, marks-1)}')
        return marks >= 2
    print(f'marks={marks} pairs={marks//2}')
    return marks == 4


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--intervals', action='store_true', help='show all adjacent markers')
    parser.add_argument('directory', type=Path)
    args = parser.parse_args()
    log, = args.directory.glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        if not summarize(lines, args.intervals):
            parser.error('Need two markers.' if args.intervals else
                         'Expected four left Shift taps. Inspect this log with --intervals.')
