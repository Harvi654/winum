"""Aggregate existing 100% frame traces without printing titles, handles or input."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from panel import prefix, handle
from roles import position
from resize import state, hit, command

motion = re.compile('hwnd='+handle+r' wayland_xy=\S+ screen_xy=(-?\d+),(-?\d+)')
press = re.compile('hwnd='+handle+r' button=0x110 state=1\b')
cursor = re.compile(r'\s*\('+handle+r'\) .*\[0020\] WM_SETCURSOR sent .* lp=([a-f0-9]+)$')
close = re.compile(r'\s*\('+handle+r'\) .*\[0010\] WM_CLOSE (?:sent|dispatched) ')


def summarize(rows):
    boxes, tops, near, last_close = {}, {}, {}, {}
    counts = defaultdict(Counter)
    last = destroyed = close_time = root = None
    marks = 0
    motion_seen = False
    for line in rows:
        if not (m := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = m.groups()
        last = round(float(line.split(':', 1)[0])*1000)
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(s)):
            k = pid, p[1]
            box = tuple(map(int, p.groups()[1:]))
            if boxes.get(k) != box:
                near.pop(k, None)
            boxes[k] = box
        elif fn == 'wayland_surface_update_state_toplevel' and (p := state.match(s)):
            tops[pid, p[1]] = int(p[2], 0)
            if tops[pid, p[1]] & 1:
                near.pop((pid,p[1]), None)
        elif fn == 'pointer_handle_motion_internal' and (p := motion.match(s)):
            motion_seen = True
            k = pid, p[1]
            if k not in boxes or tops.get(k, 1) & 1:
                continue
            x, y = map(int, p.groups()[1:])
            left, top, right, bottom = boxes[k]
            near[k] = max(left, right-8) <= x < right and top+32 <= y < bottom-32
            if near[k]:
                counts[k]['motion'] += 1
        elif fn == 'pointer_handle_leave' and (p := re.match('hwnd='+handle, s)):
            near.pop((pid,p[1]), None)
        elif fn == 'pointer_handle_button' and (p := press.match(s)):
            k = pid, p[1]
            if near.get(k):
                counts[k]['press'] += 1
        elif fn == 'spy_exit_message' and 'DefWindowProc:' not in s and (p := hit.match(s)):
            code = int(p[2],16)
            counts[pid,p[1]]['edge' if 10 <= code <= 17 else 'client' if code == 1 else 'other'] += 1
        elif fn == 'spy_enter_message' and (p := cursor.match(s)):
            code = int(p[2],16) & 65535
            counts[pid,p[1]]['cursor_edge' if 10 <= code <= 17 else 'cursor_other'] += 1
        elif fn == 'spy_enter_message' and (p := close.match(s)):
            last_close[pid,p[1]] = last
        elif fn == 'WAYLAND_SysCommand' and (p := command.match(s)) and p[1] == 'f000':
            counts[pid,p[2]]['size'] += 1
        elif fn == 'WAYLAND_DestroyWindow':
            k = pid, s.strip()
            if k == root:
                destroyed, close_time = last, last_close.get(k)
            for table in (boxes, tops, near, last_close):
                table.pop(k, None)
        elif fn == 'keyboard_handle_key' and re.search(r' key=42 scan=\w+ state=0x1\b',s):
            marks += 1
            def area(k):
                x,y,r,b = boxes[k]
                return (r-x)*(b-y)
            root = max((k for k in tops if k[0]==pid and k in boxes), key=area, default=None)
            if marks <= 16 and root:
                c = counts[root]
                others = sum((v for k,v in counts.items() if k != root and k[0]==pid), Counter())
                print(f"mark={marks} max={tops[root]&1} right_motion/press={c['motion']}/{c['press']} "
                      f"root_hit_client/edge/other={c['client']}/{c['edge']}/{c['other']} "
                      f"cursor_edge/other={c['cursor_edge']}/{c['cursor_other']} "
                      f"other_hwnd_client/edge={others['client']}/{others['edge']} size={c['size']}")
            counts.clear()
    if not motion_seen:
        print('cursor_motion_unavailable=1 ignore_right_motion_press=1')
    def elapsed(a,b):
        return b-a if a is not None and b is not None and b>=a else '?'
    print(f'marks={marks} close_to_destroy_ms={elapsed(close_time,destroyed)} destroy_to_last_ms={elapsed(destroyed,last)}')


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as rows:
        summarize(rows)
