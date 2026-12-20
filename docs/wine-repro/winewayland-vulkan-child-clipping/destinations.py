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
            fields = []
            for label, child in zip('AB', children):
                if child not in last:
                    fields.append(f'{label}=?')
                    continue
                x, y, right, bottom = last[child]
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
