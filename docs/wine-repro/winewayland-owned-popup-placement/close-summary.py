"""Aggregate only timing, numeric wait results and surface events from a local trial."""
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from roles import position, state

prefix = re.compile(r'\s*(\d+)\.(\d{3}):([a-f0-9]+):([a-f0-9]+):trace:(\w+):(\w+) (.*)')
result = re.compile(r'-> ((?:0x)?[0-9a-f]+)$')


def summarize(lines, marker):
    first, roots, boxes, live = {}, Counter(), {}, {}
    interactions, clips = [], []
    stacks, waits = defaultdict(list), defaultdict(Counter)
    last = 0
    promotions = 0
    for line in lines:
        if not any(x in line for x in (':NtWaitFor', ':clientclip:', ':WAYLAND_WindowPosChanged ',
                                       ':wayland_surface_update_state_toplevel ', ':loaddll:', ':WAYLAND_DestroyWindow ')):
            continue
        if not (m := prefix.match(line)):
            continue
        sec, ms, pid, tid, channel, fn, data = m.groups()
        t = (int(sec)*1000 + int(ms) - marker + 2**31) % 2**32 - 2**31
        key = pid, tid
        if channel == 'loaddll':
            first.setdefault(pid, key)
        elif channel == 'clientclip' and data.startswith('remote bounds '):
            clips.append((pid, t, data.split()[-1]))
        elif fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            hwnd = pid, p[1]
            x,y,r,b = map(int, p.groups()[1:])
            boxes[hwnd] = r-x, b-y
            if boxes[hwnd] == (1920,1040):
                roots[key] += 1
            if hwnd in live and (f := re.search(r' flags ([0-9a-f]+)', data)) and int(f[1],16) & 128:
                live.pop(hwnd)[1] = t
        elif fn == 'wayland_surface_update_state_toplevel' and (s := state.match(data)):
            hwnd = pid, s[1]
            w,h = boxes.get(hwnd, (0,0))
            if 640 <= w <= 660 and 462 <= h <= 482 and hwnd not in live:
                live[hwnd] = [t, None, pid]
                interactions.append(live[hwnd])
            if 1100 <= w <= 1200 and 24 <= h <= 36:
                promotions += 1
        elif fn == 'WAYLAND_DestroyWindow':
            live.pop((pid, data.strip()), None)
        elif fn in ('NtWaitForSingleObject', 'NtWaitForMultipleObjects'):
            last = max(last,t)
            stack = stacks[key,fn]
            if data.startswith(('handle ', 'type ')):
                stack.append((t, 'infinite' if '(infinite)' in data else 'finite'))
            elif stack and (s := result.fullmatch(data.strip())):
                start, limit = stack.pop()
                if t >= 0:
                    length = t-max(start,0)
                    stats = waits[key]
                    stats['returns'] += 1
                    if length >= 100:
                        stats['long'] += 1
                        stats['sum'] += length
                        stats['max'] = max(stats['max'],length)
                        stats['timeout'] += int(s[1],16) == 0x102
                        stats['infinite'] += limit == 'infinite'
    print(f'dialogs={len(interactions)} strip_top_requests={promotions} last_wait_event_ms={last}')
    for i,(start,end,pid) in enumerate(interactions[:10],1):
        def counts(at):
            if at is None:
                return '?'
            c = Counter(v for p,t,v in clips if p==pid and -100 <= t-at <= 250)
            return '/'.join(str(c[v]) for v in ('visible','empty','unavailable'))
        print(f'case={i} open_bounds={counts(start)} hide_bounds={counts(end)}')
    if not roots:
        print('root_thread=unknown')
        return
    root = roots.most_common(1)[0][0]
    for label,key in [('root_pos',root),('first_load',first.get(root[0]))]:
        if not key:
            continue
        if label == 'first_load' and key == root:
            print('first_load=same')
            continue
        w = waits[key]
        pending = sum(len(v) for (thread,_),v in stacks.items() if thread==key)
        print(f"role={label} returns={w['returns']} long={w['long']} timeout_long={w['timeout']} "
              f"infinite_long={w['infinite']} sum_long_ms={w['sum']} max_ms={w['max']} pending={pending}")


if __name__ == '__main__':
    folder = Path(sys.argv[1])
    log, = folder.glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        summarize(lines, int((folder/'watch-finished').read_text()))
