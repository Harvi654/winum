"""Aggregate only timing, numeric wait results and surface events from a local trial."""
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from roles import position, state

prefix = re.compile(r'\s*(\d+)\.(\d{3}):([a-f0-9]+):([a-f0-9]+):trace:(\w+):(\w+) (.*)')
result = re.compile(r'-> ((?:0x)?[0-9a-f]+)$')


def report_handoff(events, at, case):
    # Preserve log order for events in the same millisecond. Refuse ambiguous
    # pairings instead of attributing another WebView's frame to the page.
    def field(data, name):
        m = re.search(r'(?:^| )' + name + r'=([a-f0-9x]+)(?: |$)', data)
        return m[1] if m else None

    def matches(tag):
        return [i for i,(t,data) in enumerate(events)
                if -500 <= t-at <= 500 and data.startswith(tag + ' ')]

    old, new = matches('detach'), matches('select')
    if len(old) != 1 or len(new) != 1 or old[0] >= new[0]:
        print(f'case={case} unpaired detach={len(old)} select={len(new)}')
        return
    a,b = old[0],new[0]
    start, prev = events[a]
    end, nxt = events[b]
    h,k = field(prev,'child'),field(nxt,'child')
    p,q = field(prev,'client'),field(nxt,'client')
    if not all((h,k,p,q)):
        print(f'case={case} missing_id')
        return

    def frame(seq, child):
        return next(((t,data) for t,data in seq
                     if data.startswith('swap ') and field(data,'child') == child), None)

    before = frame(reversed(events[:a]), h)
    after = frame(((t,data) for t,data in events[a+1:] if t <= at+500), k)
    same_chain = '?'
    if before and after and field(before[1],'chain') and field(after[1],'chain'):
        same_chain = int(field(before[1],'chain') == field(after[1],'chain'))

    def size(event):
        m = event and re.search(r' size=(\d+x\d+)$', event[1])
        return m[1] if m else '?'

    gap = events[a+1:b]
    destroyed = any(data == 'destroy client=' + p for _,data in gap)
    commits = sum(data.startswith('commit ') for _,data in gap)
    updated = sum(data.startswith('update client=' + p) for _,data in gap)
    mapped = next((t for t,data in events[b+1:] if t <= at+500 and data.startswith('map ')
                   and field(data,'client') == q and field(data,'child') == k
                   and field(data,'visible') == '1' and field(data,'attached') == '1'), None)
    print(f'case={case} gap_ms={end-start} same_hwnd={int(h==k)} same_ptr={int(p==q)} '
          f'old_mapped={int(field(prev,"mapped")=="1")} destroyed_in_gap={int(destroyed)} '
          f'updates_in_gap={updated} commits_all={commits} same_chain_id={same_chain} '
          f'size={size(before)}->{size(after)} map_ms={mapped-start if mapped is not None else "?"} '
          f'swap_ms={after[0]-start if after else "?"}')


def summarize(lines, marker, handoff=False):
    first, roots, boxes, live = {}, Counter(), {}, {}
    interactions, clips = [], []
    stacks, waits = defaultdict(list), defaultdict(Counter)
    last = None
    roots_seen, destroyed = set(), {}
    activity = defaultdict(list)
    flash = defaultdict(list)
    slow = defaultdict(list)
    returned = Counter()
    client_rect = re.compile(r'hwnd=(0x[0-9a-f]+) rect=\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)')
    promotions = 0
    for line in lines:
        if not any(x in line for x in (':wayland_client_surface_destroy ', ':wayland_client_surface_update ', ':openflash:', ':NtWaitFor', ':clientclip:', ':WAYLAND_WindowPosChanged ',
                                       ':wayland_surface_reconfigure_client ', ':wayland_restack_client_surfaces ',
                                       ':wayland_surface_attach_shm ', ':wayland_surface_update_state_toplevel ', ':loaddll:', ':WAYLAND_DestroyWindow ')):
            continue
        if not (m := prefix.match(line)):
            continue
        sec, ms, pid, tid, channel, fn, data = m.groups()
        t = (int(sec)*1000 + int(ms) - marker + 2**31) % 2**32 - 2**31
        key = pid, tid
        if channel == 'openflash':
            flash[pid].append((t, data.strip()))
        elif handoff and fn in ('wayland_client_surface_destroy', 'wayland_client_surface_update'):
            if m := re.search(r'/((?:0x)?[a-f0-9]+)$', data.strip()):
                flash[pid].append((t, fn.rsplit('_',1)[1] + ' client=' + m[1]))
        elif channel == 'loaddll':
            first.setdefault(pid, key)
        elif channel == 'clientclip' and data.startswith('remote bounds '):
            clips.append((pid, t, data.split()[-1]))
        elif channel == 'clientclip' and data.startswith('remote viewport '):
            activity[pid].append((t, 'crop' if ' crop ' in data else 'reset'))
        elif fn == 'wayland_surface_reconfigure_client' and (rect := client_rect.match(data)):
            x,y,r,b = map(int, rect.groups()[1:])
            if (pid,rect[1]) in roots_seen and r-x >= 1500 and b-y >= 600:
                activity[pid].append((t, 'large'))
        elif fn == 'wayland_surface_attach_shm' and (size := re.search(r'\((\d+)x(\d+)\)', data)):
            if int(size[1]) >= 1800 and int(size[2]) >= 900:
                activity[pid].append((t, 'shm'))
        elif fn == 'wayland_restack_client_surfaces':
            if 'generation kept changing' in data:
                activity[pid].append((t, 'retry'))
            elif ' serial=' in data:
                activity[pid].append((t, 'stack'))
            elif data.startswith('client hwnd='):
                activity[pid].append((t, 'client'))
        elif fn == 'WAYLAND_WindowPosChanged' and (p := position.match(data)):
            hwnd = pid, p[1]
            x,y,r,b = map(int, p.groups()[1:])
            boxes[hwnd] = r-x, b-y
            if boxes[hwnd] == (1920,1040):
                roots[key] += 1
                roots_seen.add(hwnd)
            if hwnd in live and (f := re.search(r' flags ([0-9a-f]+)', data)) and int(f[1],16) & 128:
                live.pop(hwnd)[1] = t
        elif fn == 'wayland_surface_update_state_toplevel' and (s := state.match(data)):
            hwnd = pid, s[1]
            w,h = boxes.get(hwnd, (0,0))
            if 640 <= w <= 660 and 462 <= h <= 482 and hwnd not in live:
                live[hwnd] = [t, None, pid]
                interactions.append(live[hwnd])
            if 1100 <= w <= 1200 and 24 <= h <= 36:
                promotions += 1
        elif fn == 'WAYLAND_DestroyWindow':
            hwnd = pid, data.strip()
            live.pop(hwnd, None)
            if hwnd in roots_seen:
                destroyed[pid] = t
                roots_seen.remove(hwnd)
        elif fn in ('NtWaitForSingleObject', 'NtWaitForMultipleObjects'):
            last = t if last is None else max(last,t)
            stack = stacks[key,fn]
            if data.startswith(('handle ', 'type ')):
                stack.append((t, 'infinite' if '(infinite)' in data else 'finite'))
            elif stack and (s := result.fullmatch(data.strip())):
                start, limit = stack.pop()
                returned[key] += 1
                if t-start >= 100:
                    slow[key].append((start, t, int(s[1],16)))
                if t >= 0:
                    length = t-max(start,0)
                    stats = waits[key]
                    stats['returns'] += 1
                    if length >= 100:
                        stats['long'] += 1
                        stats['sum'] += length
                        stats['max'] = max(stats['max'],length)
                        stats['timeout'] += int(s[1],16) == 0x102
                        stats['infinite'] += limit == 'infinite'
    print(f'dialogs={len(interactions)} strip_top_requests={promotions} last_wait_event_ms={last}')
    if handoff:
        for i,(start,_,pid) in enumerate(interactions[:10],1):
            report_handoff(flash[pid], start, i)
        return
    for i,(start,end,pid) in enumerate(interactions[:10],1):
        def counts(at):
            if at is None:
                return '?'
            c = Counter(v for p,t,v in clips if p==pid and -100 <= t-at <= 250)
            return '/'.join(str(c[v]) for v in ('visible','empty','unavailable'))
        c = Counter(v for t,v in activity[pid] if -100 <= t-start <= 250)
        print(f'case={i} open_bounds={counts(start)} hide_bounds={counts(end)} '
              f"stack/client/retry={c['stack']}/{c['client']}/{c['retry']} "
              f"large/shm={c['large']}/{c['shm']} crop/reset={c['crop']}/{c['reset']}")
        if flash[pid]:
            report_flash(flash[pid], start)
    if not roots:
        print('root_thread=unknown')
        return
    if last is None:
        print('wait_trace=unavailable_or_disabled')
        return
    root = roots.most_common(1)[0][0]
    for label,key in [('root_pos',root),('first_load',first.get(root[0]))]:
        if not key:
            continue
        if label == 'first_load' and key == root:
            print('first_load=same')
            continue
        w = waits[key]
        anchor = destroyed.get(key[0])
        if anchor is not None:
            tail = [(max(a,anchor-120000),min(b,anchor),status) for a,b,status in slow[key]
                    if a < anchor and b > anchor-120000]
            lengths = [b-a for a,b,_ in tail]
            print(f'role={label} root_destroy_vs_watch_ms={anchor} full_returns={returned[key]} '
                  f'tail_long={len(tail)} max_ms={max(lengths,default=0)} '
                  f'tail_timeouts={sum(status == 258 for _,_,status in tail)}')
            for a,b,status in sorted(tail,key=lambda x:x[0]-x[1])[:3]:
                print(f'wait_ms={b-a} end_before_destroy_ms={anchor-b} result={status:#x}')
        else:
            print(f'role={label} root_destroy=unknown full_returns={returned[key]}')
        pending = sum(len(v) for (thread,_),v in stacks.items() if thread==key)
        print(f"role={label} returns={w['returns']} long={w['long']} timeout_long={w['timeout']} "
              f"infinite_long={w['infinite']} sum_long_ms={w['sum']} max_ms={w['max']} pending={pending}")


def report_flash(events, at):
    # Scope the summary to the dialog's process. Only emit known labels and offsets.
    relevant = [(t-at, data) for t,data in events if -500 <= t-at <= 500]
    counts = Counter()
    changes = []
    for dt,data in relevant:
        tag = data.split(' ',1)[0]
        if tag == 'map':
            tag = 'on' if 'visible=1' in data else 'off'
            counts['excluded'] += 'excluded=1' in data
            counts['unattached'] += 'attached=0' in data
            counts['reparent'] += 'root_change=1' in data
        elif tag in ('place','owned'):
            box = re.search(r'rect=\((-?\d+),(-?\d+)\)-\((-?\d+),(-?\d+)\)', data)
            if not box:
                counts['unknown_rect'] += 1
                continue
            x,y,r,b = map(int,box.groups())
            if r-x < 1500 or b-y < 600:
                continue
            if tag == 'place':
                tag = 'local' if 'remote=0' in data else ('mapped' if 'mapped=1' in data else 'unmapped')
        if tag in ('select','detach','on','off','drop','owned','local','unmapped'):
            changes.append(f'{tag}@{dt:+d}')
        counts[tag] += 1
    def totals(keys):
        return '/'.join(str(counts[k]) for k in keys.split())
    print(f"  commits={counts['commit']} large_mapped/unmapped/local/owned={totals('mapped unmapped local owned')} "
          f"swap/return/drop={totals('swap returned drop')} excluded/unattached/root_change={totals('excluded unattached reparent')} "
          f"unknown_rect={counts['unknown_rect']} changes={len(changes)} " + ' '.join(changes[:12]))


if __name__ == '__main__':
    handoff = sys.argv[1] == '--handoff'
    folder = Path(sys.argv[2 if handoff else 1])
    log, = folder.glob('autocad-*.log')
    with log.open(errors='replace') as lines:
        summarize(lines, int((folder/'watch-finished').read_text()), handoff)
