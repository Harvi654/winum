"""Show root frame transitions between Shift marks, without titles or handles."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict, deque
from pathlib import Path
import re
import sys

from panel import prefix, handle
from roles import position

box = r'\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)'
style = re.compile('window=' + box + r' style=(0x[a-f0-9]+|0)')
state = re.compile('hwnd=' + handle + r' window_state=(\w+) (processing|current)->state=(\w+)')
command = re.compile(r'cmd=(f000|f010|f030|f120) hwnd=' + handle + ',')
names = dict(f000='size', f010='move', f030='max', f120='restore')


nc = re.compile('hwnd '+handle+' old win '+box+' old client '+box+' new win '+box+' new client '+box)
raw = re.compile('hwnd '+handle+', rect '+box+r', flags (0x[a-f0-9]+|0), internal [01]')
hit = re.compile(r'\s*\('+handle+r'\) .*\[0084\] WM_NCHITTEST returned ([a-f0-9]+)$')


def dimensions(rect):
    x, y, r, b = rect
    return f'{x},{y}/{r-x}x{b-y}'


def summarize(lines):
    pending, styles, areas, last, sizes = {}, {}, {}, {}, {}
    events = defaultdict(lambda: deque(maxlen=6))
    commands = defaultdict(list)
    frames = defaultdict(lambda: deque(maxlen=6))
    hits = defaultdict(Counter)
    geometry = {}
    marks = 0
    for line in lines:
        if not (m := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = m.groups()
        thread = pid, tid
        if fn == 'wayland_configure_window' and (p := re.match('hwnd='+handle+' frame_trial=(keep|align) ', s)):
            frames[pid, p[1]].append('frame_trial=' + p[2])
        elif fn == 'wayland_surface_reconfigure_geometry' and (p := re.match('hwnd='+handle+' geometry='+box, s)):
            geom = dimensions(tuple(map(int, p.groups()[1:])))
            if geometry.get((pid, p[1])) != geom:
                geometry[pid, p[1]] = geom
        elif fn == 'calc_ncsize' and (p := nc.match(s)):
            coords = list(map(int, p.groups()[1:]))
            old, before, new, after = [coords[i:i+4] for i in range(0, 16, 4)]
            if old != new or before != after:
                frames[pid, p[1]].append(
                    f'nc win={dimensions(old)}->{dimensions(new)} '
                    f'client={dimensions(before)}->{dimensions(after)}')
        elif fn == 'set_raw_window_pos' and (p := raw.match(s)):
            frames[pid, p[1]].append(f'raw={dimensions(tuple(map(int, p.groups()[1:5])))} flags={p[6]}')
        elif fn == 'spy_exit_message' and 'DefWindowProc:' not in s and (p := hit.match(s)):
            value = int(p[2], 16)
            category = 'edge' if 10 <= value <= 17 else {1: 'client', 2: 'caption', 18: 'border'}.get(value, 'other')
            hits[pid, p[1]][category] += 1
        elif fn == 'WAYLAND_WindowPosChanged' and (p := position.match(s)):
            boxes = [tuple(map(int, b)) for b in re.findall(box, s)[:3]]
            flags = re.search(r' flags ([a-f0-9]+)', s)
            if len(boxes) == 3 and flags:
                pending[pid, p[1]] = thread, boxes, int(flags[1], 16)
        elif fn == 'wayland_win_data_get_config':
            styles[thread] = style.match(s)
        elif fn == 'wayland_win_data_create_wayland_surface' and (p := re.match('hwnd='+handle+' surface=', s)):
            st = styles.pop(thread, None)
            key = pid, p[1]
            record = pending.pop(key, None)
            if not st or not record or record[0] != thread:
                continue
            _, (w, c, v), flags = record
            if tuple(map(int, st.groups()[:4])) != v:
                continue
            sizes[key] = (w[2]-w[0])*(w[3]-w[1])
            bits = int(st[5], 16)
            margins = (c[0]-w[0], c[1]-w[1], w[2]-c[2], w[3]-c[3])
            info = (f'win={w[0]},{w[1]}/{w[2]-w[0]}x{w[3]-w[1]} '
                    f'insets={",".join(map(str, margins))} max={int(bool(bits & 0x1000000))} '
                    f'thick={int(bool(bits & 0x40000))} resizable={flags >> 30 & 1}')
            if last.get(key) != info:
                events[key].append(f'{info} flags={flags:08x}')
                last[key] = info
        elif fn == 'wayland_surface_update_state_toplevel' and (p := state.match(s)):
            key = pid, p[1]
            if key in last:
                areas[key] = sizes[key]
        elif fn == 'WAYLAND_SysCommand' and (p := command.match(s)):
            commands[pid, p[2]].append(names[p[1]])
        elif fn == 'WAYLAND_DestroyWindow':
            for table in (pending, areas, last, events, commands, sizes, hits, frames, geometry):
                table.pop((pid, s.strip()), None)
        elif fn == 'keyboard_handle_key' and re.search(r' key=42 scan=\w+ state=0x1\b', s):
            marks += 1
            key = max((k for k in areas if k[0] == pid), key=areas.get, default=None)
            if key is None:
                print(f'mark={marks} no_root')
            else:
                print(f'mark={marks} commands={",".join(commands[key][-6:]) or "-"}')
                if key in geometry:
                    print('  last_geometry=' + geometry[key])
                for item in events[key] or [last[key]]:
                    print(' ', item)
                for item in frames[key]:
                    print(' ', item)
                if frames[key] or hits:
                    print('  root_hits=' + (','.join(f'{k}:{v}' for k,v in sorted(hits[key].items())) or '-'),
                          'other_window_edges=' + str(sum(c['edge'] for k,c in hits.items() if k[0] == pid and k != key)))
            hits.clear()
            frames.clear()
            events.clear()
            commands.clear()
            if marks == 10:
                break
    if not marks:
        print('no_marks')


if __name__ == '__main__':
    path, = Path(sys.argv[1]).glob('autocad-*.log')
    with path.open(errors='replace') as lines:
        summarize(lines)
