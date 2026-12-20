"""Summarize vk-clip destination requests from the existing handoff logs."""
# Original, AI-assisted (Codex), LGPL-2.1-or-later.
from pathlib import Path
import re
import sys

update = re.compile(r':wayland_client_surface_update (0x[0-9a-f]+)/')
dest = re.compile(r':wayland_surface_reconfigure_client hwnd=\S+ rect=\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')
prefix = re.compile(r'\s*([0-9a-f]+:[0-9a-f]+):trace:waylanddrv:')
chain = re.compile(r'swap chain on ((?:0x)?[0-9a-f]+): (\d+)x(\d+)', re.I)


def summarize(rows):
    children, last, pending = [], {}, {}
    changed = set()
    origin = None
    unpaired = 0
    for line in rows:
        if m := chain.match(line):
            children.append(int(m[1], 16))
        elif m := prefix.match(line):
            key = m[1]
            child = pending.pop(key, None)
            if p := update.search(line):
                pending[key] = int(p[1], 16)
            elif p := dest.search(line):
                if child is None:
                    unpaired += 1
                else:
                    last[child] = tuple(map(int, p.groups()))
                    changed.add(child)
        elif m := re.match(r'phase=(first|second|back|shrink-quiet|shrink-draw) ', line):
            height = 200 if m[1].startswith('shrink') else 240
            # The first child fills the parent at root client (0,0).
            # Wine traces destinations relative to the visible window instead.
            if m[1] == 'first' and children and children[0] in last:
                x, y, r, b = last[children[0]]
                if (r-x, b-y) == (480, 240):
                    origin = x, y
                print(f'client_origin={origin}')
            fields = []
            for label, child in zip('AB', children):
                if child not in last or origin is None:
                    fields.append(f'{label}=?')
                    continue
                x, y, right, bottom = last[child]
                x, right = x-origin[0], right-origin[0]
                y, bottom = y-origin[1], bottom-origin[1]
                age = 'new' if child in changed else 'prior'
                fields.append(f'{label}={x},{y},{right},{bottom}/{age} '
                              f'over_right,bottom={max(0,right-480)},{max(0,bottom-height)}')
            print(f'phase={m[1]}', *fields, f'unpaired={unpaired}')
            changed.clear()
            unpaired = 0
    print(f'chains={len(children)} paired_children={len(set(children) & last.keys())}')


if __name__ == '__main__':
    for arch in ('x86_64', 'i686'):
        print(arch)
        with (Path(sys.argv[1]) / (arch + '.log')).open(errors='replace') as rows:
            summarize(rows)
