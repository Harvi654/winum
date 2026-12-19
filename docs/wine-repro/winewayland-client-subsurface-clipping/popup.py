"""Summarize Wine 11.23 Wayland window state around Esc without logging titles."""
from collections import Counter
import re

from pause import MASK, prefix

position = re.compile(r'hwnd (0x[0-9a-f]+) new_rects \{ window (\(-?\d+,-?\d+\)-\(-?\d+,-?\d+\)), .* flags ([0-9a-f]+)')
state = re.compile(r'hwnd=(0x[0-9a-f]+) (?:window_state=|subsurface owner=(0x[0-9a-f]+))')


def report(lines, changes_only=False, activation=False):
    styles, extended, pending = {}, {}, {}
    moves = set()
    duplicates = 0
    threads = {}
    extra = Counter()
    omitted = 0
    positions = {}
    ids, rects, roles = {}, {}, {}
    events = Counter()
    esc = None
    markers = 0

    def label(hwnd):
        if hwnd in ('(nil)', '0x0'):
            return 'none'
        return ids.setdefault(hwnd, 'W%d' % (len(ids) + 1))

    for line in lines:
        if not any(k in line for k in (' new_rects ', ' subsurface owner=', ' window_state=',
                                       ':wayland_win_data_get_config ', ':wayland_win_data_create_wayland_surface ',
                                       ' old_rects ', ':set_active_window ', ' owned by ', ' ex_style ',
                                       ':keyboard_handle_key ', ':xdg_toplevel_handle_configure ')):
            continue
        m = prefix.match(line)
        if not m:
            continue
        sec, ms, pid, tid, fn, data = m.groups()
        tick = int(sec) * 1000 + int(ms)
        if fn == 'keyboard_handle_key' and re.search(r' key=1 scan=\S+ state=0x1\b', data):
            markers += 1
            esc, app = tick, pid
            continue
        if esc is not None and (pid != app or (tick - esc) & MASK > 2000):
            continue
        if activation:
            if m := re.match(r'hwnd (0x[0-9a-f]+), rects .*?, style (0x[0-9a-f]+|0), ex_style (0x[0-9a-f]+|0) ->', data):
                styles[pid, m[1]] = m[2]
                extended[pid, m[1]] = m[3]
                continue
            if m := re.match(r'hwnd (0x[0-9a-f]+), after .*? flags [0-9a-f]+ style ([0-9a-f]{8}) old_rects ', data):
                styles[pid, m[1]] = '0x' + m[2]
                continue
            # The config trace lacks an HWND. Bind it only inside the same
            # thread's matching surface creation entry and exit.
            if fn == 'wayland_win_data_create_wayland_surface':
                if m := re.fullmatch(r'hwnd=(0x[0-9a-f]+)', data):
                    pending[pid, tid] = (m[1], None)
                elif m := re.match(r'hwnd=(0x[0-9a-f]+) surface=', data):
                    handle, style = pending.pop((pid, tid), (None, None))
                    if handle == m[1] and style:
                        styles[pid, handle] = style
                continue
            if fn == 'wayland_win_data_get_config' and (pid, tid) in pending:
                if m := re.search(r' style=(0x[0-9a-f]+|0)$', data):
                    pending[pid, tid] = (pending[pid, tid][0], m[1])
                continue
            thread = threads.setdefault((pid, tid), len(threads) + 1)
            if esc is not None:
                event = None
                if fn == 'set_active_window' and (m := re.match(r'hwnd (0x[0-9a-f]+|\(nil\)), previous (0x[0-9a-f]+|\(nil\)),', data)):
                    event = f'active_request={label(m[2])}->{label(m[1])}'
                elif m := re.match(r'moving (0x[0-9a-f]+) owned by (0x[0-9a-f]+) after ', data):
                    move = markers, tid, m[1], m[2]
                    if move in moves:
                        duplicates += 1
                        continue
                    moves.add(move)
                    event = f'move_owned={label(m[1])} owner={label(m[2])}'
                if event:
                    extra[markers] += 1
                    if fn == 'set_active_window' or extra[markers] <= 20:
                        print(f'esc={markers} +{(tick-esc)&MASK}ms T{thread} {event}')
                    else:
                        omitted += 1
                    continue
        transition = False
        if fn == 'WAYLAND_WindowPosChanged' and (m := position.match(data)):
            hwnd, rect, flags = m.groups()
            previous = rects.get(hwnd, '?')
            rects[hwnd] = rect
            bits = int(flags, 16)
            positions[pid, tid, hwnd] = (markers, tick, bits)
            action = 'show' if bits & 64 else 'hide' if bits & 128 else 'pos'
            if action == 'pos' and previous == rect:
                continue
            detail = f'{action} {previous}->{rect} last_role={roles.get(hwnd, "?")}'
        elif fn in ('wayland_surface_update_state_toplevel', 'wayland_win_data_update_wayland_state') and (m := state.match(data)):
            hwnd, owner = m.groups()
            role = 'sub/' + label(owner) if owner else 'top'
            old = roles.get(hwnd, '?')
            roles[hwnd] = role
            transition = old != '?' and role != old
            detail = f'role={old}->{role} rect={rects.get(hwnd, "?")}'
        elif fn == 'xdg_toplevel_handle_configure' and (m := re.match(r'hwnd=(0x[0-9a-f]+) (\d+x\d+)', data)):
            hwnd = m[1]
            detail = f'configure={m[2]} rect={rects.get(hwnd, "?")}'
        else:
            continue
        if esc is not None and changes_only:
            if not transition:
                continue
            last = positions.get((pid, tid, hwnd))
            suffix = 'no_position_since_esc'
            if last and last[0] == markers:
                _, when, bits = last
                activates = int(not (bits & (0x10 | 0x80)))
                suffix = (f'last_pos_ms_before={(tick-when)&MASK} flags=0x{bits:08x} '
                          f'activation_rule={activates} fullscreen={bits >> 31}')
            if activation:
                suffix += f' T{thread} style/ex={styles.get((pid, hwnd), "?")}/{extended.get((pid, hwnd), "?")}'
            print(f'esc={markers} +{(tick-esc)&MASK}ms {label(hwnd)} {detail} {suffix}')
            events[markers] += 1
        elif esc is not None:
            key = (markers, label(hwnd), detail)
            if key not in events:
                events[key] = 0
                if len(events) <= 40:
                    print(f'esc={markers} +{(tick-esc)&MASK}ms {key[1]} {detail}')
            events[key] += 1
    if activation:
        print(f'activation_or_move={sum(extra.values())} repeat_moves={duplicates} omitted={omitted}')
    if changes_only:
        print(f'esc_markers={markers} transitions={sum(events.values())}')
        return
    print(f'esc_markers={markers} events={sum(events.values())} omitted_groups={max(0,len(events)-40)}')


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument('--roles', action='store_true')
    parser.add_argument('--activation', action='store_true')
    parser.add_argument('log')
    args = parser.parse_args()
    with open(args.log, errors='replace') as stream:
        report(stream, args.roles or args.activation, args.activation)
