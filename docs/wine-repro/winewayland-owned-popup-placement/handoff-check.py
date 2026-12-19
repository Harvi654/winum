"""L3 trace check for the remote GL cache. Only emit timings and counts."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
import re
import sys
from pathlib import Path
from collections import defaultdict
from roles import position, state

line = re.compile(r'\s*(\d+)\.(\d{3}):([a-f0-9]+):[a-f0-9]+:trace:\w+:(\w+) (.*)')
child = re.compile(r'(\w+) child=(0x[a-f0-9]+) ')
swap = re.compile(r'swap child=(\w+) chain=(\w+) slot=\d+ size=(\d+)x(\d+)')


def check(lines):
    boxes, dialogs, events, swaps = {}, [], defaultdict(list), defaultdict(list)
    for row in lines:
        if not (m := line.match(row)):
            continue
        sec, ms, pid, fn, data = m.groups()
        t = int(sec)*1000 + int(ms)
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            x,y,r,b = map(int, p.groups()[1:])
            boxes[pid,p[1]] = 640 <= r-x <= 660 and 462 <= b-y <= 482
        elif fn == 'wayland_surface_update_state_toplevel' and (s := state.match(data)):
            if boxes.get((pid,s[1])) and (not dialogs or t-dialogs[-1][0] > 1000):
                dialogs.append((t,pid))
        elif ':openflash:' in row and (c := child.match(data)):
            key = pid,c[2]
            events[key].append((t,c[1],data))
            if (f := swap.match(data)) and int(f[3]) >= 1500 and int(f[4]) >= 600:
                swaps[key].append((t,f[2],f[3],f[4]))
    tested = failures = 0
    for i,(at,pid) in enumerate(dialogs,1):
        pairs = [(key,a,b) for key,frames in swaps.items() if key[0] == pid
                 for a,b in zip(frames,frames[1:]) if -500 <= b[0]-at <= 500
                 and a[1] != b[1] and a[2:] == b[2:]]
        if len(pairs) != 1:
            print(f'case={i} ambiguous_pairs={len(pairs)}')
            continue
        key,a,b = pairs[0]
        nearby = [(t,tag,data) for t,tag,data in events[key] if max(at-500,a[0]) <= t <= b[0]+50]
        removed = [t for t,tag,data in nearby if (tag == 'detach' and 'mapped=1' in data)
                   or (tag == 'map' and 'visible=0' in data)]
        delay = max([0]+[b[0]-t for t in removed])
        returned = any(tag == 'returned' and 'chain='+b[1]+' ' in data and t >= b[0]
                       for t,tag,data in nearby)
        print(f'case={i} detach_to_swap_ms={delay} removals={len(removed)} returned={int(returned)}')
        if returned:
            tested += 1
            failures += delay >= 100
    print(f'dialogs={len(dialogs)} tested={tested} long_gaps={failures}')
    return 1 if failures else 0 if tested >= 6 and tested == len(dialogs) else 2


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        sys.exit(check(lines))
