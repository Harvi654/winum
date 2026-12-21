"""Summarize saved application frame trials, including changes after the probe."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import re
import sys

from panel import handle
from resize import box, dimensions
from roles import position, trace

trial = re.compile('hwnd=' + handle + r' frame_trial=(keep|align) ')
command = re.compile(r'cmd=(f000|f010|f030|f060|f120) hwnd=' + handle + ',')
actions = dict(f000='size', f010='move', f030='max', f060='close', f120='restore')
geom = re.compile('hwnd=' + handle + ' geometry=' + box)


def events(path):
    with path.open(errors='replace') as rows:
        for line in rows:
            if (m := trace.match(line)):
                yield round(float(line.split(':', 1)[0])*1000), *m.groups()


def report(path):
    # The diagnostic logs a decision only for a matching maximized toplevel.
    roots = {(pid, p[1]) for _, pid, fn, s in events(path)
             if fn == 'wayland_configure_window' and (p := trial.match(s))}
    if len(roots) != 1:
        print(f'frame_roots={len(roots)} ambiguous_or_missing=1')
        return
    proc, root = roots.pop()
    history, gaps = [], []
    start = prev = close = destroy = last = None
    state = geometry = None
    for tick, pid, fn, s in events(path):
        if pid != proc:
            continue
        if start is None:
            start = tick
        if prev is not None and tick-prev >= 3000:
            gaps.append((tick-prev, tick))
        last = prev = tick
        info = None
        if fn == 'WAYLAND_SysCommand' and (p := command.match(s)) and p[2] == root:
            info = actions[p[1]]
            if info == 'close':
                close = tick
        elif fn == 'wayland_configure_window' and (p := trial.match(s)) and p[1] == root:
            info = p[2]
        elif fn == 'WAYLAND_WindowPosChanged' and (p := position.match(s)) and p[1] == root:
            rects = [tuple(map(int, v)) for v in re.findall(box, s)[:3]]
            if len(rects) < 3:
                continue
            w, c, _ = rects
            inset = (c[0]-w[0], c[1]-w[1], w[2]-c[2], w[3]-c[3])
            # Collapse live drag sizes while retaining changes in frame margins.
            signature = (inset, w if w[2]-w[0] in (1920,1936) else None)
            if signature != state:
                state = signature
                info = f'outer={dimensions(w)} client={dimensions(c)} inset=' + ','.join(map(str,inset))
        elif fn == 'wayland_surface_reconfigure_geometry' and (p := geom.match(s)) and p[1] == root:
            rect = tuple(map(int,p.groups()[1:]))
            if geometry != rect and rect[2]-rect[0] == 1920:
                info = 'geometry=' + dimensions(rect)
            geometry = rect
        elif fn == 'WAYLAND_DestroyWindow' and s.strip() == root:
            destroy = tick
        if info and (not history or history[-1][1] != info):
            history.append((tick-start, info))
    for at, info in history[-32:]:
        print(f'ms={at} {info}')
    def delta(a,b):
        return b-a if a is not None and b is not None and b >= a else '?'
    print(f'omitted={max(0,len(history)-32)} close_to_destroy_ms={delta(close,destroy)} '
          f'destroy_to_last_driver_ms={delta(destroy,last)}')
    for span,end in gaps[-3:]:
        print(f'driver_gap_ms={span} end_before_last_driver_ms={last-end}')


def pair(first):
    anchor = first / 'windows.txt'
    yield first
    for file in sorted(first.parent.glob('acad.*/windows.txt'), key=lambda p:p.stat().st_mtime_ns):
        if file.stat().st_mtime_ns <= anchor.stat().st_mtime_ns:
            continue
        with file.open('rb') as rows:
            if rows.read(256).startswith(b'offsets=1,2,4,5,8,9,16'):
                yield file.parent
                return


if __name__ == '__main__':
    for folder in pair(Path(sys.argv[1])):
        print('run=' + folder.name)
        logs = list(folder.glob('autocad-*.log'))
        if len(logs) == 1:
            report(logs[0])
        else:
            print('missing_or_ambiguous_logs=1')
