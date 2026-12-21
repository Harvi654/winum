"""Time cross-process WM_DESTROY pickup without exposing message contents."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict, deque
from pathlib import Path
import re
import sys
from dispatch import close, root, packet, receive, load_map
from panel import prefix
from wait_peer import PeerWindow


def tag(fn, s):
    if fn == 'peek_message' and (m := receive.match(s)):
        return f'queue{m[1]}_{m[2]}'
    if fn in ('send_inter_thread_message', 'retrieve_reply', 'NtUserPostMessage') and (m := packet.match(s)):
        return f'{fn}_{m[2]}'
    return fn


def boundary(item, now, label):
    gap = now-item['prev']
    if gap > item['longest']:
        item.update(longest=gap, before=list(item['tail']), after=[], index=item['events'],
                    peer_total=item['peers'], caller_total=item['caller']-int(label=='sender_reply'), offset=item['prev']-item['pickup'])
    if 'after' in item and len(item['after']) < 4:
        item['after'].append(label)
    item['tail'].append(label)
    item.update(prev=now, peers=0, caller=0)


stage = re.compile(r'delete_stage=(keyboard|accepted|hardware|posted) remove=([01])'
                   r'(?: same_hwnd=([01]) same_msg=([01]) same_vk=([01]) same_lp=([01]))?')
phase = re.compile(r'reply_phase=(enter|leave|submit|submitted|ready) hwnd=(0x[a-f0-9]+)')


def receiver_wait(item, fn, s, now):
    if fn not in ('NtWaitForSingleObject','NtWaitForMultipleObjects'):
        return
    stack = item['waiting'][fn]
    if s.startswith(('handle ', 'type ')):
        stack.append((now, '(infinite)' in s, PeerWindow(s)))
    elif stack and (m := re.fullmatch(r'-> ((?:0x)?[0-9a-f]+)',s)):
        at, infinite, peers = stack.pop()
        ms = now-at
        status = int(m[1],16)
        counts = item['waits']
        counts['calls'] += 1
        counts['timeouts'] += status == 0x102
        if ms > counts['longest']:
            counts['longest'] = ms
            item['slowest'] = (fn,at-item['pickup'],int(infinite),status,peers,now)


def report(rows, owners):
    gpu, slots, probe = set(), {}, Counter()
    overlaps = []
    destroyed = None
    sync = set()
    keys = defaultdict(list)
    phases = defaultdict(list)
    roots, traffic = set(), Counter()
    sender = start = main = None
    closes = defaultdict(list)
    pending, results = {}, []
    for line in rows:
        if not (p := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = p.groups()
        thread = pid,tid
        if channel == 'loaddll' and s == 'trial_role=gpu':
            gpu.add(pid)
        if channel == 'presentprobe':
            if s in ('presenter_ready=1','presenter_ready=0','create_on_presenter'):
                probe[s] += 1
            if pid in gpu and fn == 'd3dkmt_swapchain_acquire_image':
                now = round(float(line.split(':',1)[0])*1000)
                if s == 'slot_begin':
                    probe['begins'] += 1
                    slots[thread] = now
                elif s == 'slot_end' and thread in slots:
                    at = slots.pop(thread)
                    if start is not None and destroyed is None and now >= start:
                        overlaps.append(now-max(start,at))
            continue
        if fn == 'wayland_configure_window' and (m := root.match(s)):
            roots.add((pid,m[1]))
        if channel == 'sync':
            sync.add(pid)
            for active in pending.values():
                if active.get('thread') == thread:
                    receiver_wait(active,fn,s,round(float(line.split(':',1)[0])*1000))
                elif 'thread' in active and pid == active['thread'][0]:
                    for _,_,peers in active['waiting'].get('NtWaitForSingleObject',()):
                        peers.observe(tid,fn,s,round(float(line.split(':',1)[0])*1000))
            continue
        if channel == 'imm' and len(keys[pid]) < 24:
            label = None
            if re.fullmatch(r'delete_ime direct=[01] up=[01]',s):
                label = s
            elif fn in ('ImeProcessKey','ImeToAsciiEx','ImmProcessKey') and re.search(r'\bvkey 0x2e,',s):
                label = fn
                if fn == 'ImmProcessKey' and (m := re.search(r'hkl (0x[a-f0-9]+),',s)):
                    label += f' synthetic={int((int(m[1],16)>>16)&65535 == 0xe001)}'
            elif fn == 'ImmTranslateMessage' and re.search(r'msg 0x100, wparam 0xe5, lparam 0x1530001\b',s):
                label = 'translate_processkey_delete_scan'
            if label:
                keys[pid].append((round(float(line.split(':',1)[0])*1000),tid,label))
        if channel == 'msg':
            traffic[pid] += 1
            if s.startswith('reply_phase=') and (m := phase.fullmatch(s)):
                phases[thread,m[2]].append((m[1],round(float(line.split(':',1)[0])*1000)))
            if len(keys[pid]) < 24:
                label = None
                if s.startswith('delete_stage=') and (m := stage.fullmatch(s)):
                    label = f'{m[1]} remove={m[2]}'
                    if m[3]:
                        label += ' same_hwnd/msg/vk/lp=' + ''.join(m.groups()[2:])
                elif fn == 'NtUserPostMessage' and (m := packet.match(s)) and m[2]=='100' and m[3].lstrip('0')=='2e':
                    label = 'post_call'
                if label:
                    keys[pid].append((round(float(line.split(':',1)[0])*1000),tid,label))
        if fn == 'WAYLAND_SysCommand' and (m := close.match(s)) and (pid,m[1]) in roots:
            sender, main = thread,m[1]
            start = round(float(line.split(':',1)[0])*1000)
            destroyed = None
            overlaps.clear()
            times = closes[pid,main]
            times.append(start)
            pending.clear()
            results.clear()
        if not sender:
            continue
        if thread == sender and fn == 'WAYLAND_DestroyWindow' and s.strip() == main:
            destroyed = round(float(line.split(':',1)[0])*1000),dict(slots)
            sender = None
            continue
        if channel not in ('msg','waylanddrv'):
            continue
        now = round(float(line.split(':',1)[0])*1000)
        for active in pending.values():
            if 'thread' in active and thread != active['thread']:
                if thread == sender:
                    active['caller'] += 1
                elif pid == active['thread'][0]:
                    active['peers'] += 1
        if thread == sender and fn in ('send_inter_thread_message','retrieve_reply') and (m := packet.match(s)):
            hwnd,code,wp,lp = m.groups()
            if code != '2':
                continue
            if fn == 'send_inter_thread_message':
                pending[hwnd] = dict(sender=sender, sent=now, count=0, events=0, longest=0, sends=defaultdict(list), nested=[])
            elif hwnd in pending:
                item = pending.pop(hwnd)
                if item['count'] == 1:
                    boundary(item,now,'sender_reply')
                item.update(hwnd=hwnd,reply=now)
                results.append(item)
        elif pid != sender[0]:
            if fn == 'peek_message' and (m := receive.match(s)) and m[1]=='5' and m[2]=='2' and m[3] in pending:
                item = pending[m[3]]
                item['count'] += 1
                item.update(waiting=defaultdict(list), waits=Counter(), thread=thread, pickup=now, prev=now, tail=deque(maxlen=4), peers=0, caller=0)
            for item in pending.values():
                if item.get('thread') != thread:
                    continue
                boundary(item,now,tag(fn,s))
                item['events'] += 1
                if fn in ('send_inter_thread_message','retrieve_reply') and (m := packet.match(s)):
                    stack = item['sends'][m.groups()]
                    if fn == 'send_inter_thread_message':
                        stack.append(now)
                    elif stack:
                        item['nested'].append((now-stack.pop(),int(m[2],16)))
    for pid in sorted({p for p,h in roots}):
        events = keys[pid]
        for now,tid,label in events:
            print(f'delete_ms={now-events[0][0]} same_thread={int(tid==events[0][1])} stage={label}')
    if start is not None:
        if destroyed and (gpu or probe or overlaps or destroyed[1]):
            until, unfinished = destroyed
            print(f'presenter_ready={probe["presenter_ready=1"]} failed={probe["presenter_ready=0"]} '
                  f'creates={probe["create_on_presenter"]} all_gpu_slot_begins={probe["begins"]}')
            print(f'gpu_slot_waits={len(overlaps)+len(unfinished)} completed={len(overlaps)} '
                  f'pending={len(unfinished)} max_overlap_ms={max(overlaps,default=0)} '
                  f'pending_window_ms={max((until-max(start,t) for t in unfinished.values()),default=0)}')
        offsets = ",".join(str(t-times[0]) for t in times[-8:])
        print(f"root_close_count={len(times)} first_to_last_ms={times[-1]-times[0]} offsets_ms={offsets}")
    print(f'close_seen={int(start is not None)} destroy_pairs={len(results)} pending={len(pending)} '
          f'msg_processes={len(traffic)}')
    for item in results[:8]:
        matches = owners.get(int(item['hwnd'],16),set())
        label = '/'.join(next(iter(matches))) if len(matches)==1 else 'ambiguous' if matches else 'unmapped'
        sent,reply = item['sent'],item['reply']
        print(f'owner={label} after_close_ms={sent-start} total_ms={reply-sent} external_receives={item["count"]}')
        if item['count'] != 1:
            continue
        pickup = item['pickup']
        if item['thread'][0] in sync:
            w = item['waits']
            print(f'  receiver_waits={w["calls"]} timeouts={w["timeouts"]} longest_ms={w["longest"]} '
                  f'unfinished={sum(map(len,item["waiting"].values()))}')
            if 'slowest' in item:
                fn,offset,infinite,status,peers,end = item['slowest']
                if w['longest'] >= 100:
                    peers.summary(end)
                print(f'  wait={fn} from_pickup_ms={offset} infinite={infinite} result={status:#x}')
        times = {}
        for role in ('thread','sender'):
            for name,ms in phases[item[role],item['hwnd']]:
                if (name=='ready') != (role=='sender') or ms < pickup:
                    continue
                if ms > reply and name not in ('submitted','leave'):
                    break
                if name == 'enter' and 'enter' in times:
                    break
                times.setdefault(name,ms-pickup)
        if times:
            print('  from_pickup_ms ' + ' '.join(f"{key}={times.get(key, '?')}"
                  for key in ('enter','submit','submitted','leave','ready')))
        print(f'  to_pickup_ms={pickup-sent} pickup_to_reply_ms={reply-pickup} '
              f'receiver_events={item["events"]} longest_gap_ms={max(item["longest"],reply-item["prev"])}')
        if 'before' in item:
            print(f'  gap_start_ms={item["offset"]} after_event={item["index"]} '
                  f'peer_events={item["peer_total"]} sender_events={item["caller_total"]}')
            print('  before=' + ','.join(item['before']) + ' after=' + ','.join(item['after']))
        for length,code in sorted(item['nested'],reverse=True)[:3]:
            if length >= 100:
                print(f'  receiver_send_msg={code:04x} elapsed_ms={length}')
    return results


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit('Usage: receiver.py LOG_DIRECTORY ...')
    for index,name in enumerate(sys.argv[1:],1):
        if len(sys.argv)>2:
            print(f'run={index}')
        folder = Path(name)
        path, = folder.glob('autocad-*.log')
        with path.open(errors='replace') as rows:
            report(rows,load_map(folder/'owners.local'))
