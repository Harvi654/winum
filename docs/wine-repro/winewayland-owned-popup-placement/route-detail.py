"""Show anonymous Delete posts and WM_DESTROY recipients in a metrics log."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys
from panel import prefix

packet = re.compile(r'hwnd (0x[a-f0-9]+) msg ([a-f0-9]+) .* wp ([a-f0-9]+) lp ([a-f0-9]+)')
queue = re.compile(r'got type (6|7) msg (10[0145]) .* hwnd (0x[a-f0-9]+) wp ([a-f0-9]+) lp ([a-f0-9]+)')
spy = re.compile(r'\s*\((0x[a-f0-9]+)\) .*\[([a-f0-9]{4})\] WM_')
root = re.compile(r'hwnd=(0x[a-f0-9]+) frame_trial=(?:keep|align) ')
close = re.compile(r'cmd=f060 hwnd=(0x[a-f0-9]+),')


def report(rows):
    roots, observations, names = set(), defaultdict(Counter), {}
    start = owner = main = None
    pending, replies = {}, []
    first, events = {}, []
    def name(hwnd):
        return 'W%d' % names.setdefault(hwnd,len(names)+1)

    for line in rows:
        if not (p := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = p.groups()
        if fn == 'wayland_configure_window' and (m := root.match(s)):
            roots.add((pid,m[1]))
        elif fn == 'WAYLAND_SysCommand' and (m := close.match(s)) and (pid,m[1]) in roots:
            start = round(float(line.split(':',1)[0])*1000)
            owner, main = (pid,tid), m[1]
            pending.clear()
            replies.clear()
        elif fn == 'WAYLAND_DestroyWindow' and owner and owner[0] == pid and s.strip() == main:
            owner = None
        elif fn == 'spy_enter_message' and (m := spy.match(s)):
            obs = observations[pid,m[1]]
            obs['spy'] += 1
            if m[2] == '0002':
                obs['destroy'] += 1
            if m[2] == '0007' and pid in first and len(events)<32:
                dt = round(float(line.split(':',1)[0])*1000)-first[pid]
                if 0 <= dt <= 750:
                    events.append(f'{dt}ms focus {name(m[1])}')
        elif fn == 'peek_message' and (m := queue.match(s)):
            kind, code, hwnd, wp, lp = m.groups()
            action = 'hardware' if kind == '7' else 'posted_queue'
        elif fn in ('send_inter_thread_message','retrieve_reply','NtUserPostMessage') and (m := packet.match(s)):
            hwnd, code, wp, lp = m.groups()
            if code == '2' and owner == (pid,tid):
                now = round(float(line.split(':',1)[0])*1000)
                key = hwnd,wp,lp
                if fn == 'send_inter_thread_message':
                    pending[key] = now
                elif fn == 'retrieve_reply' and key in pending:
                    sent = pending.pop(key)
                    replies.append((now-sent, sent-start, hwnd, observations[pid,hwnd].copy()))
            if fn != 'NtUserPostMessage' or code not in ('100','101','104','105'):
                continue
            action = 'post_call'
        else:
            continue
        if fn not in ('peek_message','NtUserPostMessage') or int(wp,16)!=46 or (int(lp,16)>>16)&511 != 0x153:
            continue
        tick = round(float(line.split(':',1)[0])*1000)
        down = code in ('100','104')
        if action == 'hardware' and down and tick-first.get(pid,-10000)>750:
            first[pid] = tick
        if pid in first and len(events)<32 and 0 <= tick-first[pid] <= 750:
            direction = 'down' if down else 'up'
            events.append(f'{tick-first[pid]}ms {action}_{direction} {name(hwnd)}')
    for event in events:
        print(event)
    print(f'destroy_pairs={len(replies)}')
    for elapsed, at, hwnd, obs in sorted(replies,reverse=True)[:5]:
        print(f'after_close_ms={at} elapsed_ms={elapsed} target={name(hwnd)} main={int(hwnd==main)} '
              f'local_spy={obs["spy"]} local_destroy={obs["destroy"]}')


if __name__ == '__main__':
    for i, folder in enumerate(sys.argv[1:],1):
        path, = Path(folder).glob('autocad-*.log')
        print(f'run={i}')
        with path.open(errors='replace') as rows:
            report(rows)
