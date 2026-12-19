"""Summarize Wine 11.23 Wayland window state around Esc without logging titles."""
from collections import Counter
import re
import sys

from pause import MASK, prefix

position = re.compile(r'hwnd (0x[0-9a-f]+) new_rects \{ window (\(-?\d+,-?\d+\)-\(-?\d+,-?\d+\)), .* flags ([0-9a-f]+)')
state = re.compile(r'hwnd=(0x[0-9a-f]+) (?:window_state=|subsurface owner=(0x[0-9a-f]+))')


def report(lines):
    ids, rects, roles = {}, {}, {}
    events = Counter()
    esc = None
    markers = 0

    def label(hwnd):
        return ids.setdefault(hwnd, 'W%d' % (len(ids) + 1))

    for line in lines:
        if not any(k in line for k in (' new_rects ', ' subsurface owner=', ' window_state=',
                                       ':keyboard_handle_key ', ':xdg_toplevel_handle_configure ')):
            continue
        m = prefix.match(line)
        if not m:
            continue
        sec, ms, pid, _, fn, data = m.groups()
        tick = int(sec) * 1000 + int(ms)
        if fn == 'keyboard_handle_key' and re.search(r' key=1 scan=\S+ state=0x1\b', data):
            markers += 1
            esc, app = tick, pid
            continue
        if esc is not None and (pid != app or (tick - esc) & MASK > 2000):
            continue
        if fn == 'WAYLAND_WindowPosChanged' and (m := position.match(data)):
            hwnd, rect, flags = m.groups()
            previous = rects.get(hwnd, '?')
            rects[hwnd] = rect
            bits = int(flags, 16)
            action = 'show' if bits & 64 else 'hide' if bits & 128 else 'pos'
            if action == 'pos' and previous == rect:
                continue
            detail = f'{action} {previous}->{rect} last_role={roles.get(hwnd, "?")}'
        elif fn in ('wayland_surface_update_state_toplevel', 'wayland_win_data_update_wayland_state') and (m := state.match(data)):
            hwnd, owner = m.groups()
            role = 'sub/' + label(owner) if owner else 'top'
            old = roles.get(hwnd, '?')
            roles[hwnd] = role
            detail = f'role={old}->{role} rect={rects.get(hwnd, "?")}'
        elif fn == 'xdg_toplevel_handle_configure' and (m := re.match(r'hwnd=(0x[0-9a-f]+) (\d+x\d+)', data)):
            hwnd = m[1]
            detail = f'configure={m[2]} rect={rects.get(hwnd, "?")}'
        else:
            continue
        if esc is not None:
            key = (markers, label(hwnd), detail)
            if key not in events:
                events[key] = 0
                if len(events) <= 40:
                    print(f'esc={markers} +{(tick-esc)&MASK}ms {key[1]} {detail}')
            events[key] += 1
    print(f'esc_markers={markers} events={sum(events.values())} omitted_groups={max(0,len(events)-40)}')


if __name__ == '__main__':
    with open(sys.argv[1], errors='replace') as stream:
        report(stream)
