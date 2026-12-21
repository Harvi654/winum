"""Correlate close-thread replies and classify Delete queue observations locally."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys
from panel import prefix

trial = re.compile(r'hwnd=(0x[0-9a-f]+) frame_trial=(?:keep|align) ')
command = re.compile(r'cmd=f060 hwnd=(0x[0-9a-f]+),')
packet = re.compile(r'hwnd (\w+) msg ([a-f0-9]+) .* wp (\w+) lp (\w+)')
receive = re.compile(r'got type (\d+) msg ([a-f0-9]+) .* hwnd (\w+) wp (\w+) lp (\w+)')
status = re.compile(r'got reply \w+ \(err=(-?\d+)\)')
end = re.compile(r'\s*\((0x[0-9a-f]+)\) .*\[([a-f0-9]{4})\] WM_\w+ returned ')


def report(rows):
    roots, keys = set(), Counter()
    owner = start = root = None
    pending = {}
    matched = missed = 0
    long = []
    by_target = defaultdict(list)
    for line in rows:
        if not (p := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = p.groups()
        if fn == 'wayland_configure_window' and (m := trial.match(s)):
            roots.add((pid,m[1]))
        q = receive.match(s) if channel == 'msg' and fn == 'peek_message' else None
        if q and q[2] in ('100','101','104','105') and int(q[4],16) == 0x2e:
            if (int(q[5],16) >> 16) & 0x1ff == 0x153:
                keys[int(q[1]), int(q[2],16)&1] += 1
        if fn == 'WAYLAND_SysCommand' and (m := command.match(s)) and (pid,m[1]) in roots:
            start = round(float(line.split(':',1)[0])*1000)
            root, owner = (pid,m[1]), tid
            pending.clear()
            by_target.clear()
            matched = missed = 0
            long.clear()
        if not owner or pid != root[0]:
            continue
        if fn == 'WAYLAND_DestroyWindow' and s.strip() == root[1]:
            owner = None
            continue
        if tid != owner and not pending:
            continue
        now = round(float(line.split(':',1)[0])*1000)
        if tid == owner and fn in ('send_inter_thread_message','retrieve_reply') and (m := packet.match(s)):
            # Use parameters only as local matching keys. Notify and callback
            # sends can lack a reply. Never report unmatched sends as waits.
            key = m.groups()
            target = key[:2]
            if fn == 'send_inter_thread_message':
                if key not in pending:
                    by_target[target].append(key)
                pending[key] = [now, None, None, None, 0]
            else:
                item = pending.pop(key,None)
                if item is None:
                    missed += 1
                    continue
                by_target[target].remove(key)
                matched += 1
                sent, receiver, seen, returned, count = item
                if now-sent >= 500:
                    err = status.search(s)
                    long.append((now-sent, sent-start, int(key[1],16), err[1] if err else '?',
                                 count, seen-sent if seen is not None else '?',
                                 returned-sent if returned is not None else '?'))
        elif tid != owner and q and q[1] in ('0','1','5'):
            for key in by_target.get((q[3],q[2]),()):
                item = pending[key]
                if key[2:] == (q[4],q[5]):
                    item[4] += 1
                    if item[1] is None:
                        item[1:3] = tid, now
        elif tid != owner and fn == 'spy_exit_message' and 'DefWindowProc:' not in s and (m := end.match(s)):
            for key in by_target.get((m[1],format(int(m[2],16),'x')),()):
                item = pending[key]
                if item[1] == tid:
                    item[3] = now
    print('delete_records_by_type_down/up=' + (','.join(
        f'{kind}:{keys[kind,0]}/{keys[kind,1]}' for kind in sorted({k for k,_ in keys})) or '-'))
    print(f'close_seen={int(start is not None)} destroyed={int(start is not None and owner is None)} '
          f'paired={matched} unpaired_replies={missed} long_pairs={len(long)}')
    for elapsed,at,msg,err,count,seen,returned in sorted(long,reverse=True)[:8]:
        print(f'after_close_ms={at} msg={msg:04x} send_to_reply_ms={elapsed} status={err} '
              f'local_matches={count} receive_ms={seen} possible_return_ms={returned}')


if __name__ == '__main__':
    for i, folder in enumerate(sys.argv[1:],1):
        path, = Path(folder).glob('autocad-*.log')
        print(f'run={i}')
        with path.open(errors='replace') as rows:
            report(rows)
