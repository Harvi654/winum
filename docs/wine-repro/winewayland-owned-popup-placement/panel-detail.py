"""Read existing panel/delete logs. Emit only numeric geometry, roles and key routing."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from panel import prefix, rect, handle
from roles import position

box = r'\(-?\d+,-?\d+\)-\(-?\d+,-?\d+\)'
client = re.compile(r'(?:client=)?'+handle+'/'+handle)
msg = re.compile(r'got type 7 msg ([0-9a-f]+) .* hwnd (\w+) wp ([0-9a-f]+) lp ([0-9a-f]+)')
fields = re.compile('hwnd='+handle+r' (geometry|size)=('+box+r'|\d+x\d+)')


def summarize(lines):
    ids, api, windows, stacks, pending, last, props = {}, {}, {}, {}, {}, {}, defaultdict(dict)
    order = defaultdict(list)
    configs = defaultdict(list)
    prev, clicks, focus = {}, {}, {}
    drops = Counter()
    creates = Counter()
    marks = deletes = 0

    def name(key):
        return ids.setdefault(key, len(ids)+1)

    for row in lines:
        if not (m := prefix.match(row)):
            continue
        pid,tid,ch,fn,s = m.groups()
        thread = pid,tid
        # Reconfigure logs only the root. Pair only the immediate same-thread
        # destination after an update, allowing the intervening GL clip traces.
        if fn != 'wayland_surface_reconfigure_client' and ch != 'clientclip':
            pending.pop(thread,None)
        if ch == 'msg':
            if s.startswith('got type '):
                prev.pop(thread,None)
            if p := msg.match(s):
                code = int(p[1],16)
                if code == 0x201:
                    clicks[pid] = p[2]
                if code in (0x100,0x101,0x104,0x105) and int(p[3],16)==0x2e:
                    deletes += 1
                    prev[thread] = code
                    if deletes <= 6:
                        same = lambda table: '?' if pid not in table else int(table[pid]==p[2])
                        print(f'delete_msg={code:#x} target=W{name((pid,p[2]))} '
                              f'same_last_click={same(clicks)} same_keyboard_surface={same(focus)} '
                              f'scan={(int(p[4],16)>>16)&255:#x} extended={(int(p[4],16)>>24)&1}')
            elif (p := re.match(r'dropping msg ([a-f0-9]+)',s)) and prev.get(thread)==int(p[1],16):
                drops[prev.pop(thread)] += 1
            continue
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(s)):
            windows[pid,p[1]] = re.findall(box,s)[:3]
        elif fn == 'WAYLAND_DestroyWindow':
            key = pid,s.strip()
            for pair in [k for k in last if k[:2]==key or (k[0],k[2])==key]:
                del last[pair]
            for group in (windows,stacks,props,configs):
                group.pop(key,None)
        elif fn == 'xdg_toplevel_handle_configure' and (p := re.match('hwnd='+handle+r' (\d+x\d+,(?:0x)?[a-f0-9]+)',s)):
            seq = configs[pid,p[1]]
            if not seq or seq[-1]!=p[2]:
                seq.append(p[2])
        elif p := fields.match(s):
            props[pid,p[1]][p[2]] = p[3]
        elif fn in ('wayland_vulkan_surface_create','wayland_opengl_surface_create') and (p := client.match(s)):
            api[pid,p[1],p[2]] = 'VK' if 'vulkan' in fn else 'GL'
            creates[api[pid,p[1],p[2]]] += 1
        elif fn == 'wayland_client_surface_update' and (p := client.match(s)):
            pending[thread] = (pid,p[1],p[2])
        elif fn == 'wayland_client_surface_destroy' and (p := client.match(s)):
            api.pop((pid,p[1],p[2]),None)
        elif fn == 'wayland_surface_reconfigure_client' and (p := re.match('hwnd='+handle,s)):
            k = pending.pop(thread,None)
            if k and (r := rect.search(s)):
                last[pid,p[1],k[1]] = api.get(k,'?'),r[0][5:]
        elif fn == 'wayland_restack_client_surfaces' and ' serial=' in s:
            order[thread] = []
        elif ch == 'openflash':
            if p := re.match('commit root='+handle,s):
                stacks[pid,p[1]] = order.pop(thread,[])
            elif (p := re.match('(place|owned) child='+handle,s)) and (r := rect.search(s)):
                x,y,b,c = map(int,r.groups())
                if b-x>=600 and c-y>=300:
                    role = 'O' if p[1]=='owned' else 'L' if 'remote=0' in s else 'R' if 'mapped=1' in s else 'U'
                    order[thread].append((role,name((pid,p[2])),p[2]))
        elif fn == 'keyboard_handle_key' and (p := re.search('hwnd='+handle+r' key=(42|111) scan=\w+ state=0x1\b',s)):
            focus[pid] = p[1]
            if p[2]=='111':
                continue
            marks += 1
            if marks>15:
                continue
            root = pid,p[1]
            if root not in stacks:
                def area(k):
                    x,y,r,b = map(int,re.findall(r'-?\d+',windows[k][0]))
                    return (r-x)*(b-y)
                root = max((k for k in stacks if k[0]==pid and windows.get(k)),key=area,default=root)
            print(f'mark={marks} window/client/visible={"/".join(windows.get(root,[]))} '
                  f'geometry={props[root].get("geometry","?")} size={props[root].get("size","?")} '
                  f'configs={",".join(configs[root][-5:]) or "-"}')
            configs.clear()
            for role,n,hwnd in stacks.get(root,[])[:8]:
                kind,dest = last.get((*root,hwnd),('?','?'))
                print(f'  {role}{n} api={kind} last_dest={dest} child_visible={windows.get((pid,hwnd),["?"])[-1]}')
    if marks:
        print(f"create_calls_vk={creates['VK']} create_calls_gl={creates['GL']}")
    if deletes:
        print(f'delete_queue={deletes} possible_drops={sum(drops.values())}')
    if not marks and not deletes:
        print('no_matching_events')


if __name__ == '__main__':
    for i,arg in enumerate(sys.argv[1:],1):
        print(f'log={i}')
        log, = Path(arg).glob('autocad-*.log')
        with log.open(errors='replace') as lines:
            summarize(lines)
