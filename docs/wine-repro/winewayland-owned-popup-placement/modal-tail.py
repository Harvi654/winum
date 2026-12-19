"""Summarize the first two file dialogs and strip teardown. Numeric output only."""
from pathlib import Path
import re
import sys
from roles import position, state, trace
from dialogs import stamp, flags

config = re.compile(r'window=\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\) style=(0x[0-9a-f]+|0)\b')
handle = re.compile(r'(0x[0-9a-f]+)\b')


def report(folder):
    logs = list(folder.glob('autocad-*.log'))
    if len(logs) != 1:
        print('missing_or_ambiguous_log=1')
        return
    summary = folder / 'exit-summary.txt'
    if summary.exists():
        for line in summary.read_text().splitlines():
            if re.fullmatch(r'post_watch_samples=\d+ span_ms=\d+ leader_cpu_ms=\d+', line):
                print(line)
    tags, pending, styles, last, events = {}, {}, {}, {}, []
    dialogs = []
    with logs[0].open(errors='replace') as lines:
        for line in lines:
            m = trace.match(line)
            if not m:
                continue
            pid, fn, data = m.groups()
            ts = stamp.match(line)
            tick = int(ts[1])*1000 + int(ts[2])
            thread = line[ts.end():].split(':trace:', 1)[0]
            if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
                key = pid, p[1]
                x, y, r, b = map(int, p.groups()[1:])
                if 1100 <= r-x <= 1200 and 24 <= b-y <= 36:
                    tags[key] = 'strip'
                elif 640 <= r-x <= 660 and 462 <= b-y <= 482:
                    tags[key] = 'dialog'
                f = flags.search(data)
                pending[key] = f[1] if f else '?'
                if key not in tags or not f or not int(f[1], 16) & 0x80:
                    continue
                event = 'hide'
            elif fn == 'wayland_win_data_get_config' and (p := config.match(data)):
                styles[thread] = int(p[5], 16)
                continue
            elif fn == 'wayland_win_data_create_wayland_surface' and data.startswith('hwnd='):
                h = handle.match(data[5:])
                if h and ' surface=' in data:
                    key = pid, h[1]
                    style = styles.pop(thread, None)
                    if key in tags and style is not None:
                        pending[key] = pending.get(key, '?').split()[0] + ' disabled=%d' % bool(style & 0x08000000)
                else:
                    styles.pop(thread, None)
                continue
            elif fn == 'WAYLAND_DestroyWindow' and (p := handle.match(data)):
                key = pid, p[1]
                event = 'destroy'
            elif fn in ('wayland_surface_update_state_toplevel', 'wayland_win_data_update_wayland_state') and (p := state.match(data)):
                key = pid, p[1]
                event = 'top' if p[2] == 'window_state=' else 'sub'
            else:
                continue
            if key not in tags:
                continue
            info = pending.get(key, '?')
            current = event, info.partition(' disabled=')[2]
            if current == last.get(key):
                continue
            last[key] = current
            if tags[key] == 'dialog' and event == 'top' and not any(k == key for k, _ in dialogs):
                dialogs.append((key, tick))
            events.append((tick, key, tags[key], event, info))
            if event == 'destroy':
                tags.pop(key)
    print(f'file_size_dialogs={len(dialogs)}')
    for index, (dialog, start) in enumerate(dialogs[:2], 1):
        end = next((t for t,k,_,e,_ in events if k == dialog and e == 'destroy' and t >= start), None)
        stop = min((end or start+15000)+300, dialogs[index][1]-1 if index < len(dialogs) else start+60000)
        names = {}
        for t,k,tag,event,info in events:
            if k[0] != dialog[0] or (k != dialog and tag != 'strip') or not start-500 <= t <= stop:
                continue
            alias = names.setdefault(k, len(names)+1)
            detail = ' flags='+info if event in ('sub','top') else ''
            print(f'case={index} dt_ms={t-start} {tag}{alias} {event}{detail}')


if __name__ == '__main__':
    first = Path(sys.argv[1])
    folders = [first]
    if len(sys.argv) > 2:
        folders.extend(map(Path, sys.argv[2:]))
    else:
        watch = first/'windows.txt'
        later = sorted((p for p in first.parent.glob('acad.*/windows.txt')
                        if p.stat().st_mtime > watch.stat().st_mtime and
                        (p.parent/'exit-summary.txt').exists()), key=lambda p:p.stat().st_mtime)
        if later:
            folders.append(later[0].parent)
    for folder in folders:
        print(folder.name if re.fullmatch(r'acad\.[a-zA-Z0-9]+', folder.name) else 'trial')
        report(folder)
