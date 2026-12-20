"""Summarize large Vulkan destinations at left Shift, without handles or text."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from pathlib import Path
import re
import sys

box = r'\(-?\d+,-?\d+\)-\(-?\d+,-?\d+\)'
trace = re.compile(r'\s*\d+\.\d+:([a-f0-9]+):([a-f0-9]+):trace:clientclip:\w+ (\w+) child=(0x[a-f0-9]+)(.*)')
decision = re.compile(rf' input=({box}) buffer=(\d+)x(\d+) limit=(\d+)x(\d+) clip=({box}) src=({box}) dest=({box})')


def coords(s):
    return tuple(map(int, re.findall(r'-?\d+', s)))


def summarize(lines):
    ids, parents, last = {}, {}, {}
    marks = calls = 0
    tiny = set()
    for line in lines:
        if m := trace.match(line):
            pid, tid, event, hwnd, data = m.groups()
            key = pid, hwnd
            group = pid, tid, hwnd
            if event == 'ancestor':
                if b := re.fullmatch(rf' depth=(\d+) bounds=({box})', data):
                    if b[1] == '1':
                        parents[group] = []
                    parents.setdefault(group, []).append(coords(b[2])[3])
            elif event == 'unavailable':
                parents[group] = None
            elif event == 'vk' and (p := decision.fullmatch(data)):
                calls += 1
                edges = parents.pop(group, [])
                if p[2] == p[3] == '2':
                    tiny.add(key)
                x, y, r, b = coords(p[1])
                if r-x < 600 or b-y < 300:
                    last.pop(key, None)
                    continue
                w, h, mw, mh = map(int, p.groups()[1:5])
                l, t, right, bottom = coords(p[6])
                flags = []
                if edges is None:
                    flags.append('unavailable')
                elif right <= l or bottom <= t:
                    flags.append('empty')
                elif (l,t,right,bottom) == (0,0,r-x,b-y):
                    flags.append('full')
                if (r-x,b-y) != (w,h):
                    flags.append('size')
                if right > mw or bottom > mh:
                    flags.append('limit')
                if coords(p[7]) != (0,0,0,0):
                    flags.append('crop')
                elif p[8] != p[1]:
                    flags.append('covered')
                name = ids.setdefault(key, len(ids)+1)
                lower = min(edges)+y if edges else '?'
                last[key] = (f'V{name} input={p[1]} image={w}x{h} limit={mw}x{mh} '
                             f'parent_bottom={lower} clip={p[6]} src={p[7]} dest={p[8]} '
                             f'saw_2x2={int(key in tiny)} checks={",".join(flags) or "none"}')
        elif ':key:keyboard_handle_key ' in line and re.search(r' key=42 scan=\w+ state=0x1\b', line):
            marks += 1
            if marks <= 8:
                print(f'mark={marks} updated={len(last)}')
                for value in list(last.values())[:8]:
                    print(' ', value)
            last.clear()
    print(f'marks={marks} vk_decisions={calls}')


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        summarize(lines)
