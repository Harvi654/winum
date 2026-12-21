"""Use WM_NCHITTEST screen points and the close thread's trace gaps only."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from edges import close, cursor, hit, position, prefix, state, handle

point = re.compile(r'\s*\('+handle+r'\) .*\[0084\] WM_NCHITTEST sent .* lp=([a-f0-9]+)$')
number = re.compile(r'\s*\(0x[a-f0-9]+\) .*\[([a-f0-9]{4})\] ')
nclick = re.compile(r'\s*\('+handle+r'\) .*\[00a1\] WM_NCLBUTTONDOWN .* wp=([a-f0-9]+) ')
returned = re.compile(r'\s*\('+handle+r'\) .*\[0010\] WM_CLOSE returned ')


def signed(v):
    return ((v & 65535) ^ 32768) - 32768


style = re.compile('hwnd '+handle+r', after \S+, swp .*? flags [a-f0-9]+ style ([a-f0-9]{8}) old_rects ')
create = re.compile(r'\s*\('+handle+r'\) .*\[(?:0081|0001)\] WM_(?:NC)?CREATE sent ')
parent = re.compile(r' ex=[a-f0-9]{8} style=([a-f0-9]{8}) .* parent='+handle+r' menu=')


def relation(target, root, parents, styles):
    if target == root:
        return 'root'
    k = target
    for level in range(1, 25):
        if k not in styles:
            return 'unknown'
        if not (styles[k] & 0x40000000):
            return 'child' if level > 1 else 'nonchild'
        if k not in parents:
            break
        k = parents[k]
        if k == root:
            return f'child_depth_{level}'
    return 'child'


def strips(root, boxes, roles):
    """Report long narrow rectangles near the last known outer edges."""
    x,y,r,b = boxes[root]
    result = []
    for key,(a,c,d,e) in boxes.items():
        if key == root or key[0] != root[0]:
            continue
        for axis,lo,hi,start,end,overlap,span in (
            ('LR',a,d,x,r,min(e,b)-max(c,y),b-y),
            ('TB',c,e,y,b,min(d,r)-max(a,x),r-x),
        ):
            if not (0 < hi-lo <= 32 and span > 0 and overlap*2 >= span):
                continue
            for side,near,far in ((axis[0],start-hi,start-lo),(axis[1],lo-end,hi-end)):
                if near <= 16 and far >= -16:
                    result.append(f"{side}[{near},{far})/{roles.get(key,'?')}")
    return sorted(result)


def summarize(rows, detail=False, borders=False):
    roles = {}
    styles, parents, creating, names = {}, {}, {}, {}
    targets, distances = defaultdict(Counter), defaultdict(Counter)
    boxes, areas, states, active = {}, {}, {}, {}
    points = defaultdict(list)
    counts = defaultdict(Counter)
    last = root = shutdown = None
    marks = 0

    def choose(pid):
        return max((k for k in areas if k[0] == pid), key=areas.get, default=None)

    for line in rows:
        if not (m := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = m.groups()
        thread = pid, tid
        last = round(float(line.split(':', 1)[0])*1000)
        if detail:
            if channel == 'win' and (p := style.match(s)):
                styles[pid,p[1]] = int(p[2],16)
            if fn == 'spy_enter_message':
                creating.pop(thread,None)
                if p := create.match(s):
                    creating[thread] = pid,p[1]
            elif fn == 'SPY_DumpStructure' and thread in creating and (p := parent.search(s)):
                target = creating.pop(thread)
                parents[target] = pid,p[2]
                styles[target] = int(p[1],16)
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(s)):
            boxes[pid,p[1]] = tuple(map(int,p.groups()[1:]))
        elif fn == 'wayland_win_data_update_wayland_state' and (p := re.match('hwnd='+handle+' subsurface owner=', s)):
            roles[pid,p[1]] = 'sub'
        elif fn == 'wayland_surface_update_state_toplevel' and (p := state.match(s)):
            k = pid,p[1]
            roles[k] = 'top'
            if k in boxes:
                x,y,r,b = boxes[k]
                areas[k] = (r-x)*(b-y)
                states[k] = int(p[2],0) & 1
                active[pid] = choose(pid)
        elif fn == 'keyboard_handle_key' and re.search(r' key=42 scan=\w+ state=0x1\b',s):
            marks += 1
            root = active.get(pid)
            if borders:
                if root and marks <= 20:
                    found = strips(root, boxes, roles)
                    print(f"mark={marks} max={states[root]} strips={len(found)} " + ' '.join(found[:8]))
                continue
            if root and marks <= 20:
                c = counts[root]
                if detail and c['right']:
                    print(f"mark={marks} right={c['right']} inside_1_2/3_4/5_8="
                          + '/'.join(str(distances[root][i]) for i in range(3)))
                    for (n,role), total in targets[root].most_common(3):
                        print(f'  W{n} role={role} hits={total}')
                if not detail and (c['right'] or c['edge0'] or c['edge1'] or c['click'] or not states[root]):
                    print(f"mark={marks} hits={c['hits']} right={c['right']} "
                          f"right_root/child_or_other={c['self']}/{c['right']-c['self']} "
                          f"right_client/edge={c['client']}/{c['resize']} "
                          f"root_edges_restored/max={c['edge0']}/{c['edge1']} "
                          f"edge_cursor_click={c['click']} nc_down={c['down']}")
            counts.clear()
            targets.clear()
            distances.clear()
        elif fn == 'spy_enter_message' and 'DefWindowProc:' not in s:
            k = active.get(pid)
            if k and (p := point.match(s)):
                lp = int(p[2],16)
                x,y = signed(lp),signed(lp >> 16)
                left,top,right,bottom = boxes[k]
                near = not states[k] and left <= x < right and right-x <= 8 and top+32 <= y < bottom-32
                points[thread,p[1]].append((k,near,states[k],marks,right-x))
            elif k and (p := cursor.match(s)):
                lp = int(p[2],16)
                if ((lp >> 16) & 65535) in (0x201,0xa1) and 10 <= (lp & 65535) <= 17:
                    counts[k]['click'] += 1
            elif k and (p := nclick.match(s)) and 10 <= int(p[2],16) <= 17:
                counts[k]['down'] += 1
            elif (p := close.match(s)) and (root if marks else k) == (pid,p[1]):
                shutdown = dict(start=last, prev=last, thread=thread, root=(pid,p[1]), gaps=[], messages=Counter(), stack=[], other=Counter(), label="start")
        elif fn == 'spy_exit_message' and 'DefWindowProc:' not in s:
            if (p := hit.match(s)) and points[thread,p[1]]:
                k, near, maximized, interval, distance = points[thread,p[1]].pop()
                if marks == interval:
                    c = counts[k]
                    code = int(p[2],16)
                    edge = 10 <= code <= 17
                    c['hits'] += 1
                    if edge and k[1] == p[1]:
                        c['edge'+str(maximized)] += 1
                    if near:
                        if detail:
                            target = pid,p[1]
                            n = names.setdefault(target, len(names)+1)
                            targets[k][n,relation(target,k,parents,styles)] += 1
                            distances[k][0 if distance <= 2 else 1 if distance <= 4 else 2] += 1
                        c['right'] += 1
                        c['self'] += k[1] == p[1]
                        c['client'] += code == 1
                        c['resize'] += edge
            elif shutdown and (p := returned.match(s)) and (pid,p[1]) == shutdown['root']:
                shutdown['return'] = last - shutdown['start']
        elif fn == 'WAYLAND_DestroyWindow':
            k = pid,s.strip()
            for group in boxes,areas,states,styles,parents,names,roles:
                group.pop(k,None)
            if active.get(pid) == k:
                active[pid] = choose(pid)
            if shutdown and shutdown['root'] == k:
                shutdown['destroy'] = last - shutdown['start']

        if shutdown and thread != shutdown['thread'] and pid == shutdown['root'][0] and 'finished' not in shutdown:
            shutdown['other'][fn] += 1
        if shutdown and thread == shutdown['thread'] and 'finished' not in shutdown:
            label = fn if detail else channel if channel in ('win','waylanddrv','key','message') else 'other'
            if fn in ('spy_enter_message','spy_exit_message') and (p := number.match(s)):
                if fn == 'spy_enter_message':
                    shutdown['messages'][p[1]] += 1
                    label = 'enter_' + p[1]
                else:
                    label = 'exit_' + p[1]
            gap = last - shutdown['prev']
            if gap >= 500:
                shutdown['gaps'].append((gap,shutdown['prev']-shutdown['start'],shutdown['label'],label,
                                         '/'.join(shutdown['stack'][-4:]) or '-',
                                         sum(shutdown['other'].values()), shutdown['other'].most_common(2)))
            shutdown['other'].clear()
            if label.startswith('enter_'):
                shutdown['stack'].append(label[6:])
            elif label.startswith('exit_') and shutdown['stack'] and shutdown['stack'][-1] == label[5:]:
                shutdown['stack'].pop()
            shutdown.update(prev=last,label=label)
            if 'destroy' in shutdown:
                shutdown['finished'] = True

    if borders:
        print(f'marks={marks}')
        return
    if not shutdown and detail:
        print(f'marks={marks} close_thread=unidentified')
    if shutdown:
        gaps = shutdown['gaps']
        print(f"close_return_ms={shutdown.get('return','?')} destroy_ms={shutdown.get('destroy','?')} "
              f"thread_gaps_500ms={len(gaps)} sum_ms={sum(g[0] for g in gaps)} "
              f"top_messages={shutdown['messages'].most_common(4)}")
        for gap,at,before,after,stack,total,common in sorted(gaps,reverse=True)[:5]:
            if detail:
                print(f'  open_messages={stack} other_events={total} frequent={common}')
            print(f'  after_close_ms={at} gap_ms={gap} {before}->{after}')


if __name__ == '__main__':
    log, = Path(sys.argv[-1]).glob('autocad-*.log')
    with log.open(errors='replace') as rows:
        summarize(rows, detail="--detail" in sys.argv[1:], borders="--borders" in sys.argv[1:])
