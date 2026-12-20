"""Summarize geometry at left Shift presses. Never print raw input, titles or handles."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from roles import position

prefix = re.compile(r'\s*\d+\.\d+:([a-f0-9]+):([a-f0-9]+):trace:(\w+):(\w+) (.*)')
rect = re.compile(r'rect=\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')
handle = r'(0x[a-f0-9]+)'


def summarize(lines):
    ids, roots, config, scales, stacks = {}, {}, {}, {}, {}
    batches, destinations = defaultdict(list), defaultdict(Counter)
    changes, keys = Counter(), Counter()
    marks = 0

    def label(h):
        return ids.setdefault(h, len(ids)+1)

    for line in lines:
        if not (m := prefix.match(line)):
            continue
        pid, tid, channel, fn, data = m.groups()
        thread = pid, tid
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            x,y,r,b = map(int,p.groups()[1:])
            roots[pid,p[1]] = (x,y,r-x,b-y)
        elif fn == 'WAYLAND_DestroyWindow':
            key = pid,data.strip()
            for group in (roots,config,scales,stacks,destinations):
                group.pop(key,None)
        elif fn == 'xdg_toplevel_handle_configure' and (p := re.match('hwnd='+handle+r' (\d+x\d+),',data)):
            config[pid,p[1]] = p[2]
        elif fn == 'wp_fractional_scale_handle_scale' and (p := re.match('hwnd='+handle+r' scale=([\d.]+)',data)):
            scales[pid,p[1]] = p[2]
        elif fn == 'wayland_surface_reconfigure_client' and (p := re.match('hwnd='+handle,data)):
            if box := rect.search(data):
                x,y,r,b = map(int,box.groups())
                if r-x >= 600 and b-y >= 300:
                    destinations[pid,p[1]][x,y,r,b] += 1
        elif channel == 'clientclip':
            for tag in ('visible','empty','unavailable','crop','reset'):
                if tag in data:
                    changes[tag] += 1
        elif fn == 'wayland_restack_client_surfaces' and ' serial=' in data:
            batches[thread] = []
        elif channel == 'openflash':
            if p := re.match('commit root='+handle,data):
                stacks[pid,p[1]] = batches.pop(thread,[])
            elif (p := re.match('(place|owned) child='+handle,data)) and (box := rect.search(data)):
                x,y,r,b = map(int,box.groups())
                if r-x >= 600 and b-y >= 300:
                    role = 'O' if p[1]=='owned' else 'L' if 'remote=0' in data else 'R' if 'mapped=1' in data else 'U'
                    batches[thread].append(f'{role}{label((pid,p[2]))}({x},{y},{r},{b})')
        elif channel == 'msg':
            keys['msg_trace'] = 1
            if p := re.match(r'got type 7 msg (100|101|104|105) .* wp (?:0x)?0*2e lp ([0-9a-f]+)',data):
                keys['vk_down' if p[1] in ('100','104') else 'vk_up'] += 1
                keys['extended'] += bool(int(p[2],16) & 0x1000000)
        elif channel == 'key' and 'Translating key ' in data and '(002e)' in data:
            keys['translate'] += 1
        elif fn == 'keyboard_handle_key' and (p := re.search('hwnd='+handle+r' key=(42|111|83) scan=(\w+) state=(\w+)',data)):
            if p[2] != '42':
                button = 'del' if p[2]=='111' else 'pad'
                keys[button+('_down' if int(p[4],0) else '_up')] += 1
                keys['scan153'] += int(p[3],0)==0x153
                continue
            if not int(p[4],0):
                continue
            marks += 1
            root = pid,p[1]
            if root not in stacks:
                root = max((k for k in stacks if k[0]==pid and k in roots),
                           key=lambda k: roots[k][2]*roots[k][3],default=root)
            if marks <= 15:
                print(f'mark={marks} root={roots.get(root,"?")} config={config.get(root,"?")} '
                      f'scale={scales.get(root,"?")} stack=' + ' '.join(stacks.get(root,[])[:10]))
                print('  destinations='+' '.join(f'{k}x{n}' for k,n in destinations[root].most_common(4))+
                      ' bounds/empty/unknown/crop/reset='+'/'.join(str(changes[k]) for k in
                      ('visible','empty','unavailable','crop','reset')))
            destinations.clear()
            changes.clear()
    print(f'marks={marks} ' + ' '.join(f'{k}={keys[k]}' for k in
          ('del_down','del_up','pad_down','pad_up','scan153','translate','msg_trace','vk_down','vk_up','extended')))


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        summarize(lines)
