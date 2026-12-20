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


def summarize(rows):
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
        if fn == 'WAYLAND_WindowPosChanged' and (p := position.match(s)):
            boxes[pid,p[1]] = tuple(map(int,p.groups()[1:]))
        elif fn == 'wayland_surface_update_state_toplevel' and (p := state.match(s)):
            k = pid,p[1]
            if k in boxes:
                x,y,r,b = boxes[k]
                areas[k] = (r-x)*(b-y)
                states[k] = int(p[2],0) & 1
                active[pid] = choose(pid)
        elif fn == 'keyboard_handle_key' and re.search(r' key=42 scan=\w+ state=0x1\b',s):
            marks += 1
            root = active.get(pid)
            if root and marks <= 20:
                c = counts[root]
                if c['right'] or c['edge0'] or c['edge1'] or c['click'] or not states[root]:
                    print(f"mark={marks} hits={c['hits']} right={c['right']} "
                          f"right_root/child_or_other={c['self']}/{c['right']-c['self']} "
                          f"right_client/edge={c['client']}/{c['resize']} "
                          f"root_edges_restored/max={c['edge0']}/{c['edge1']} "
                          f"edge_cursor_click={c['click']} nc_down={c['down']}")
            counts.clear()
        elif fn == 'spy_enter_message' and 'DefWindowProc:' not in s:
            k = active.get(pid)
            if k and (p := point.match(s)):
                lp = int(p[2],16)
                x,y = signed(lp),signed(lp >> 16)
                left,top,right,bottom = boxes[k]
                near = not states[k] and left <= x < right and right-x <= 8 and top+32 <= y < bottom-32
                points[thread,p[1]].append((k,near,states[k],marks))
            elif k and (p := cursor.match(s)):
                lp = int(p[2],16)
                if ((lp >> 16) & 65535) in (0x201,0xa1) and 10 <= (lp & 65535) <= 17:
                    counts[k]['click'] += 1
            elif k and (p := nclick.match(s)) and 10 <= int(p[2],16) <= 17:
                counts[k]['down'] += 1
            elif (p := close.match(s)) and root == (pid,p[1]):
                shutdown = dict(start=last, prev=last, thread=thread, root=root, gaps=[], messages=Counter())
        elif fn == 'spy_exit_message' and 'DefWindowProc:' not in s:
            if (p := hit.match(s)) and points[thread,p[1]]:
                k, near, maximized, interval = points[thread,p[1]].pop()
                if marks == interval:
                    c = counts[k]
                    code = int(p[2],16)
                    edge = 10 <= code <= 17
                    c['hits'] += 1
                    if edge and k[1] == p[1]:
                        c['edge'+str(maximized)] += 1
                    if near:
                        c['right'] += 1
                        c['self'] += k[1] == p[1]
                        c['client'] += code == 1
                        c['resize'] += edge
            elif shutdown and (p := returned.match(s)) and (pid,p[1]) == shutdown['root']:
                shutdown['return'] = last - shutdown['start']
        elif fn == 'WAYLAND_DestroyWindow':
            k = pid,s.strip()
            for group in boxes,areas,states:
                group.pop(k,None)
            if active.get(pid) == k:
                active[pid] = choose(pid)
            if shutdown and shutdown['root'] == k:
                shutdown['destroy'] = last - shutdown['start']

        if shutdown and thread == shutdown['thread'] and 'finished' not in shutdown:
            label = channel if channel in ('win','waylanddrv','key','message') else 'other'
            if fn in ('spy_enter_message','spy_exit_message') and (p := number.match(s)):
                if fn == 'spy_enter_message':
                    shutdown['messages'][p[1]] += 1
                    label = 'enter_' + p[1]
                else:
                    label = 'exit_' + p[1]
            gap = last - shutdown['prev']
            if gap >= 500:
                shutdown['gaps'].append((gap,shutdown['prev']-shutdown['start'],shutdown['label'],label))
            shutdown.update(prev=last,label=label)
            if 'destroy' in shutdown:
                shutdown['finished'] = True

    if shutdown:
        gaps = shutdown['gaps']
        print(f"close_return_ms={shutdown.get('return','?')} destroy_ms={shutdown.get('destroy','?')} "
              f"thread_gaps_500ms={len(gaps)} sum_ms={sum(g[0] for g in gaps)} "
              f"top_messages={shutdown['messages'].most_common(4)}")
        for gap,at,before,after in sorted(gaps,reverse=True)[:4]:
            print(f'  after_close_ms={at} gap_ms={gap} {before}->{after}')


if __name__ == '__main__':
    log, = Path(sys.argv[1]).glob('autocad-*.log')
    with log.open(errors='replace') as rows:
        summarize(rows)
