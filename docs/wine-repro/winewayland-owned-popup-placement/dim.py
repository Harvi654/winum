"""Aggregate two left Shift pairs without exporting titles, keys or coordinates."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import argparse
import re

from panel import prefix, handle, rect as surface_rect
from roles import position


def gaps(times):
    intervals = sorted(b-a for a,b in zip(times, times[1:]) if b >= a)
    if not intervals:
        return '-'
    return f'{intervals[(95*len(intervals)-1)//100]}/{intervals[-1]}'


class Dispatch:
    """Pair nested mouse callbacks per thread and window, excluding DefWindowProc."""
    pattern = re.compile(r'\s*\(' + handle + r'\) .*\[0200\] WM_MOUSEMOVE (sent|dispatched|returned) ')

    def __init__(self):
        self.stack = defaultdict(list)
        self.calls = defaultdict(list)
        self.sent = self.seen = self.unmatched = 0

    def record(self, line, tid, fn, data):
        if fn not in ('spy_enter_message', 'spy_exit_message') or 'DefWindowProc:' in data:
            return
        self.seen += 1
        if not (p := self.pattern.match(data)):
            return
        now = round(float(line.split(':', 1)[0])*1000)
        key = tid, p[1]
        if fn == 'spy_enter_message' and p[2] != 'returned':
            self.stack[key].append((now, p[2]))
            self.sent += p[2] == 'sent'
        elif fn == 'spy_exit_message' and p[2] == 'returned':
            if not self.stack[key]:
                self.unmatched += 1
                return
            start, kind = self.stack[key].pop()
            if kind == 'dispatched' and now >= start:
                self.calls[key].append((start, now))

    def report(self):
        print(f'  spy_events={self.seen} dispatched_pairs={sum(map(len,self.calls.values()))} '
              f'sent_moves={self.sent} unmatched={self.unmatched+sum(map(len,self.stack.values()))}')
        for rank, rows in enumerate(sorted(self.calls.values(), key=len, reverse=True)[:3], 1):
            rows.sort()
            durations = [b-a for a,b in rows]
            between = [c-b for (_,b),(c,_) in zip(rows,rows[1:]) if c >= b]
            print(f'  target_rank={rank} moves={len(rows)} handler_p50/p95/max_ms={stats(durations)} '
                  f'between_p50/p95/max_ms={stats(between)} handler_ge16ms={sum(t>=16 for t in durations)}')


def stats(values):
    if not values:
        return '-'
    values = sorted(values)
    return '/'.join(str(values[(p*len(values)-1)//100]) for p in (50,95,100))


class Activity:
    """Compare small-window updates in full 50 ms bins with sustained motion."""

    def __init__(self, start):
        self.start = start
        self.dispatch = Dispatch()
        self.points = defaultdict(list)
        self.shm = Counter()
        self.windows = defaultdict(Counter)
        self.threads = defaultdict(Counter)
        self.events = defaultdict(Counter)
        self.sizes = defaultdict(Counter)
        self.sub_calls = Counter()
        self.last = {}
        self.moves = defaultdict(Counter)

    def track(self, stage, hwnd, xy, slot):
        key = stage, hwnd
        if key in self.last and self.last[key] != xy:
            self.moves[key][slot] += 1
        self.last[key] = xy

    def record(self, line, tid, fn, data):
        ms = round(float(line.split(':', 1)[0])*1000) - self.start
        slot = ms // 50
        if fn == 'wayland_surface_reconfigure_subsurface':
            h = re.match('hwnd=' + handle + ' ', data)
            box = surface_rect.search(data)
            if h and box:
                self.sub_calls[h[1]] += 1
                self.track('sub', h[1], (int(box[1]), int(box[2])), slot)
        elif fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            self.track('win', p[1], (int(p[2]), int(p[3])), slot)
        elif fn == 'WAYLAND_DestroyWindow':
            for stage in ('win', 'sub'):
                self.last.pop((stage, data.strip()), None)
        self.events[tid][slot] += 1
        if fn == 'pointer_handle_motion_internal' and (
                p := re.search(r' screen_xy=(-?\d+),(-?\d+)', data)):
            self.points[slot].append(tuple(map(int, p.groups())))
        return slot

    def compare(self, h, active):
        # Compare cadence without assuming the two coordinate origins agree.
        stages = []
        for stage in ('win', 'sub'):
            rows = self.moves[stage, h]
            bins = {k: v for k,v in rows.items() if k in active}
            stages.append(bins)
        win, sub = stages
        print(f'    sub_calls={self.sub_calls[h]} active_moves_win/sub={sum(win.values())}/{sum(sub.values())} '
              f'bins_both/win_only/sub_only={len(win.keys() & sub.keys())}/'
              f'{len(win.keys()-sub.keys())}/{len(sub.keys()-win.keys())}')

    def report(self, span, ids):
        if self.dispatch.seen:
            self.dispatch.report()
        active = set()
        for slot, points in self.points.items():
            if 0 <= slot < span//50 and len(points) >= 3 and any(
                    max(axis)-min(axis) >= 5 for axis in zip(*points)):
                active.add(slot)
        moving = set().union(*(set(w) for w in self.windows.values()))
        print(f'  bins50={span//50} active={len(active)} no_change={len(active-moving)} '
              f'no_shm={len(active-self.shm.keys())} neither={len(active-moving-self.shm.keys())}')
        print(f'  active_motion={sum(len(self.points[k]) for k in active)} '
              f'sub_calls_all={sum(self.sub_calls.values())}')
        for h in sorted(self.windows, key=lambda h: sum(self.windows[h].values()), reverse=True)[:5]:
            changes = self.windows[h]
            tid = self.threads[h].most_common(1)[0][0]
            width, height = self.sizes[h].most_common(1)[0][0]
            missing = active-changes.keys()
            print(f'  W{ids[h]} common_size={width}x{height} changes={sum(changes.values())} '
                  f'active_changes={sum(changes[k] for k in active)} no_change={len(missing)} '
                  f'quiet_thread={len(missing-self.events[tid].keys())}')
            self.compare(h, active)


def summarize(lines, intervals=False, activity=False):
    ids = {}
    marks = 0
    start = None
    for line in lines:
        if not (m := prefix.match(line)):
            continue
        pid, tid, channel, fn, data = m.groups()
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
                if activity:
                    bins = Activity(now)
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
            if activity:
                bins.report(span, ids)
            if intervals:
                if activity:
                    bins = Activity(now)
                start = now
                motion.clear()
                changes.clear()
                previous.clear()
                counts.clear()
                continue
            start = None
        elif start is not None and pid == owner and activity and channel == 'message':
            bins.dispatch.record(line, tid, fn, data)
        elif start is not None and pid == owner and channel in ('cursor', 'waylanddrv'):
            if activity:
                slot = bins.record(line, tid, fn, data)
            if fn == 'pointer_handle_motion_internal':
                motion.append(round(float(line.split(':', 1)[0])*1000))
            elif fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
                counts['pos'] += 1
                rect = x,y,r,b = tuple(map(int,p.groups()[1:]))
                if 0 < r-x <= 800 and 0 < b-y <= 160:
                    counts['small'] += 1
                    if p[1] in previous and previous[p[1]] != rect:
                        if activity:
                            ids.setdefault(p[1], len(ids)+1)
                            bins.windows[p[1]][slot] += 1
                            bins.threads[p[1]][tid] += 1
                            bins.sizes[p[1]][r-x,b-y] += 1
                        changes[p[1]].append(round(float(line.split(':', 1)[0])*1000))
                previous[p[1]] = rect
            elif fn == 'WAYLAND_DestroyWindow':
                counts['destroy'] += 1
                previous.pop(data.strip(), None)
            elif p := re.search(r' shm_buffer=\S+ \((\d+)x(\d+)\)', data):
                if 0 < int(p[1]) <= 800 and 0 < int(p[2]) <= 160:
                    counts['shm'] += 1
                    if activity:
                        bins.shm[slot] += 1
    if intervals:
        print(f'marks={marks} intervals={max(0, marks-1)}')
        return marks >= 2
    print(f'marks={marks} pairs={marks//2}')
    return marks == 4


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--intervals', action='store_true', help='show all adjacent markers')
    parser.add_argument('--activity', action='store_true', help='compare active 50 ms bins')
    parser.add_argument('directory', type=Path)
    args = parser.parse_args()
    log, = args.directory.glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        if not summarize(lines, args.intervals, args.activity):
            parser.error('Need two markers.' if args.intervals else
                         'Expected four left Shift taps. Inspect this log with --intervals.')
