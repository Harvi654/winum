"""Summarize trace activity between mouse callbacks without exporting input."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from dim import Dispatch, stats
from panel import prefix

message = re.compile(r'\s*\(0x[a-f0-9]+\) .*\[([a-f0-9]{4})\] ')
marker = re.compile(r' key=42 scan=\w+ state=(?:0x)?1\b')
labels = {'WAYLAND_WindowPosChanging': 'changing', 'WAYLAND_WindowPosChanged': 'changed',
          'wayland_surface_reconfigure_subsurface': 'sub', 'wayland_surface_attach_shm': 'shm',
          'pointer_handle_motion_internal': 'motion'}


def top(counts):
    return ','.join(f'{key}={n}' for key,n in counts.most_common(5)) or '-'


class Pair:
    def __init__(self):
        self.dispatch = Dispatch()
        self.events = defaultdict(list)
        self.pointer = []

    def add(self, line, ms, tid, channel, fn, data):
        if channel == 'message':
            self.dispatch.record(line, tid, fn, data)
            if fn not in ('spy_enter_message', 'spy_exit_message') or 'DefWindowProc:' in data:
                return
            if not (p := message.match(data)):
                return
            tag = ('in' if fn == 'spy_enter_message' else 'out') + p[1]
        elif channel in ('cursor', 'waylanddrv'):
            tag = labels.get(fn, channel)
            if tag == 'motion':
                self.pointer.append(ms)
        else:
            return
        self.events[tid].append((ms, tag))

    def report(self, number):
        if not self.dispatch.calls:
            print(f'pair={number} no_completed_mouse_dispatch=1')
            return False
        (tid, _), calls = max(self.dispatch.calls.items(), key=lambda item: len(item[1]))
        calls.sort()
        self.pointer.sort()
        events = sorted(self.events[tid], key=lambda row: row[0])
        times = [t for t,_ in events]
        long = active = 0
        spans, quiet, samples = [], [], []
        entries, silence, occupied = Counter(), Counter(), Counter()
        for (_,a),(b,_) in zip(calls, calls[1:]):
            if b-a < 40:
                continue
            long += 1
            points = self.pointer[bisect_right(self.pointer,a):bisect_left(self.pointer,b)]
            if len(points) < 3 or points[-1]-points[0] < (b-a)/2:
                continue
            active += 1
            rows = events[bisect_right(times,a):bisect_left(times,b)]
            timeline = [(a,'out0200'), *rows, (b,'in0200')]
            stack = []
            longest = -1
            for (t,tag),(end,nxt) in zip(timeline, timeline[1:]):
                if tag.startswith('in'):
                    stack.append(tag[2:])
                    entries[tag[2:]] += 1
                elif tag.startswith('out'):
                    if stack and stack[-1] == tag[3:]:
                        stack.pop()
                    else:
                        stack.clear()
                context = stack[-1] if stack else 'outside'
                occupied[context] += end-t
                if end-t > longest:
                    longest = end-t
                    boundary = f'{tag}->{nxt}'
            silence[boundary] += 1
            spans.append(b-a)
            quiet.append(longest)
            samples.append((b-a, longest, len(points), len(rows), boundary))
        print(f'pair={number} moves={len(calls)} gaps_ge40={long} with_motion={active} '
              f'gap_p50/p95/max_ms={stats(spans)} quiet_p50/p95/max_ms={stats(quiet)}')
        print(f'  innermost_ms={top(occupied)} entries={top(entries)} quiet_edges={top(silence)}')
        for span, pause, moves, count, edge in sorted(samples, reverse=True)[:3]:
            print(f'  gap_ms={span} quiet_ms={pause} motion={moves} thread_events={count} edge={edge}')
        return True


def summarize(lines):
    marks, pair, valid = 0, None, True
    for line in lines:
        if not (m := prefix.match(line)):
            continue
        pid, tid, channel, fn, data = m.groups()
        if channel == 'key' and fn == 'keyboard_handle_key' and marker.search(data):
            marks += 1
            if pair is None:
                pair, owner = Pair(), pid
            elif owner != pid:
                return False
            else:
                valid = pair.report(marks//2) and valid
                pair = None
        elif pair is not None and owner == pid:
            pair.add(line, round(float(line.split(':',1)[0])*1000), tid, channel, fn, data)
    return valid and marks == 4


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        if not summarize(lines):
            sys.exit('Expected four Shift markers and completed WM_MOUSEMOVE dispatches in both pairs.')
