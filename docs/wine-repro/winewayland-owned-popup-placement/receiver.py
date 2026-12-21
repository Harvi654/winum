"""Time cross-process WM_DESTROY pickup without exposing message contents."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import sys
from dispatch import close, root, packet, receive, load_map
from panel import prefix


def report(rows, owners):
    roots, traffic = set(), Counter()
    sender = start = main = None
    pending, results = {}, []
    for line in rows:
        if not (p := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = p.groups()
        thread = pid,tid
        if fn == 'wayland_configure_window' and (m := root.match(s)):
            roots.add((pid,m[1]))
        if channel == 'msg':
            traffic[pid] += 1
        if fn == 'WAYLAND_SysCommand' and (m := close.match(s)) and (pid,m[1]) in roots:
            sender, main = thread,m[1]
            start = round(float(line.split(':',1)[0])*1000)
            pending.clear()
            results.clear()
        if not sender:
            continue
        if thread == sender and fn == 'WAYLAND_DestroyWindow' and s.strip() == main:
            sender = None
            continue
        if channel not in ('msg','waylanddrv'):
            continue
        now = round(float(line.split(':',1)[0])*1000)
        if thread == sender and fn in ('send_inter_thread_message','retrieve_reply') and (m := packet.match(s)):
            hwnd,code,wp,lp = m.groups()
            if code != '2':
                continue
            if fn == 'send_inter_thread_message':
                pending[hwnd] = dict(sent=now, count=0, events=0, longest=0, sends=defaultdict(list), nested=[])
            elif hwnd in pending:
                item = pending.pop(hwnd)
                item.update(hwnd=hwnd,reply=now)
                results.append(item)
        elif pid != sender[0]:
            if fn == 'peek_message' and (m := receive.match(s)) and m[1]=='5' and m[2]=='2' and m[3] in pending:
                item = pending[m[3]]
                item['count'] += 1
                item.update(thread=thread, pickup=now, prev=now)
            for item in pending.values():
                if item.get('thread') != thread:
                    continue
                item['events'] += 1
                item['longest'] = max(item['longest'],now-item['prev'])
                item['prev'] = now
                if fn in ('send_inter_thread_message','retrieve_reply') and (m := packet.match(s)):
                    stack = item['sends'][m.groups()]
                    if fn == 'send_inter_thread_message':
                        stack.append(now)
                    elif stack:
                        item['nested'].append((now-stack.pop(),int(m[2],16)))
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
        print(f'  to_pickup_ms={pickup-sent} pickup_to_reply_ms={reply-pickup} '
              f'receiver_events={item["events"]} longest_gap_ms={max(item["longest"],reply-item["prev"])}')
        for length,code in sorted(item['nested'],reverse=True)[:3]:
            if length >= 100:
                print(f'  receiver_send_msg={code:04x} elapsed_ms={length}')


if __name__ == '__main__':
    folder = Path(sys.argv[1])
    path, = folder.glob('autocad-*.log')
    with path.open(errors='replace') as rows:
        report(rows,load_map(folder/'owners.local'))
