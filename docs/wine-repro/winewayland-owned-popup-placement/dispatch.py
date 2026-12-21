"""Distinguish sender-side spy traces from receives and inspect Delete reposts."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter
from pathlib import Path
import re
import sys
from panel import prefix

# Wine spy.c uses a braced, truncated class when the title is empty.
def hint(s):
    m = re.match(r'\s*\(0x[0-9a-f]+\) L?"\{([^}]{1,13})\}"',s)
    if m:
        for name in ('Chrome_', 'CefBrowser', 'HwndWrapper', 'Afx:', 'Edit', 'RICHEDIT', 'Static', 'WindowsForms'):
            if m[1].lower().startswith(name.lower()):
                return name
    return '?'

header = re.compile(r'\s*\((0x[0-9a-f]+)\) .*\[([a-f0-9]{4})\] ')
packet = re.compile(r'hwnd (0x[a-f0-9]+) msg ([a-f0-9]+) .* wp (\w+) lp (\w+)')
receive = re.compile(r'got type (\d+) msg ([a-f0-9]+) .* hwnd (0x[a-f0-9]+) wp (\w+) lp (\w+)')
root = re.compile(r'hwnd=(0x[a-f0-9]+) frame_trial=(?:keep|align) ')
close = re.compile(r'cmd=f060 hwnd=(0x[a-f0-9]+),')


def load_map(path):
    owners = {}
    if path.is_file():
        for row in path.read_text(errors='replace').splitlines():
            if m := re.fullmatch(r'((?:0x)?[0-9a-fA-F]+) (acad|webview2|unknown|other) (unknown|wpf|chrome|afx|edit|other)',row):
                owners.setdefault(int(m[1],16),set()).add((m[2],m[3]))
    return owners


def report(rows,owners=None):
    roots, classes, sends = set(), {}, {}
    owner = start = main = None
    results, keys = [], []
    presses = {}
    for line in rows:
        if not (p := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = p.groups()
        thread = pid,tid
        if fn == 'wayland_configure_window' and (m := root.match(s)):
            roots.add((pid,m[1]))
        elif fn == 'WAYLAND_SysCommand' and (m := close.match(s)) and (pid,m[1]) in roots:
            start = round(float(line.split(':',1)[0])*1000)
            owner, main = thread, m[1]
            sends.clear()
            results.clear()
        elif fn == 'WAYLAND_DestroyWindow' and thread == owner and s.strip() == main:
            owner = None
        elif fn == 'spy_enter_message' and (m := header.match(s)):
            hwnd, code = m.groups()
            if code == '0002':
                classes[pid,hwnd] = hint(s),tid,'sent from tid ' in s
            if pid in presses and code in ('0007','0290','0291','0100','0101'):
                item = presses[pid]
                if 0 <= float(line.split(':',1)[0])-item['at'] <= .75:
                    if code == '0007':
                        item.setdefault('focus',hint(s))
                    elif re.search(r' wp=0*2e\b',s):
                        item['events'][code] += 1
        elif fn == 'peek_message' and (q := receive.match(s)):
            kind,code,hwnd,wp,lp = q.groups()
            if owner and code == "2" and hwnd in sends and thread != owner and kind in ('0','1','5'):
                sends[hwnd]['local' if pid==owner[0] else 'external'] += 1
            if code == '100' and wp.lstrip('0')=='2e' and (int(lp,16)>>16)&511==0x153:
                tick = float(line.split(':',1)[0])
                if kind == '7' and (pid not in presses or tick-presses[pid]['at']>.75):
                    item = dict(at=tick,thread=tid,hwnd=hwnd,events=Counter())
                    presses[pid] = item
                    keys.append(item)
                if pid in presses and tick-presses[pid]['at']<=.75:
                    presses[pid]['events']['queue_'+kind] += 1
        elif fn == 'peek_message' and s.startswith('dropping msg 100') and pid in presses:
            item = presses[pid]
            if tid == item['thread'] and 0 <= float(line.split(':',1)[0])-item['at'] <= .05:
                item['events']['near_drop'] += 1
        elif fn in ('send_inter_thread_message','retrieve_reply','NtUserPostMessage') and (m := packet.match(s)):
            hwnd,code,wp,lp = m.groups()
            if fn == 'NtUserPostMessage':
                if pid in presses and code=='100' and wp.lstrip('0')=='2e' and (int(lp,16)>>16)&511==0x153:
                    item = presses[pid]
                    if 0 <= float(line.split(':',1)[0])-item['at'] <= .75:
                        item['events']['same_thread_post' if tid==item['thread'] else 'other_thread_post'] += 1
                continue
            if thread != owner or code != '2':
                continue
            tick = round(float(line.split(':',1)[0])*1000)
            if fn == 'send_inter_thread_message':
                label, sender, remote = classes.get((pid,hwnd),('?',None,False))
                sends[hwnd] = dict(handle=int(hwnd,16), at=tick, hint=label, sender_spy=int(sender==tid and remote), local=0, external=0)
            elif hwnd in sends:
                info = sends.pop(hwnd)
                results.append((info,tick-info['at']))
    for i,item in enumerate(keys[:8],1):
        c = item['events']
        print(f"delete={i} same/other_thread_post={c['same_thread_post']}/{c['other_thread_post']} "
              f"ime_down/up={c['0290']}/{c['0291']} nearby_drop100={c['near_drop']} "
              f"focus_hint={item.get('focus','?')} hardware/posted={c['queue_7']}/{c['queue_6']}")
    for info,elapsed in results[:8]:
        if owners is not None:
            matches = owners.get(info['handle'],set())
            label = '/'.join(next(iter(matches))) if len(matches)==1 else 'ambiguous' if matches else 'unmapped'
            print(f"observed_process/class={label}")
        print(f"after_close_ms={info['at']-start} elapsed_ms={elapsed} class_hint={info['hint']} "
              f"sender_spy={info['sender_spy']} receive_local/external={info['local']}/{info['external']}")


if __name__ == '__main__':
    for i, folder in enumerate(sys.argv[1:],1):
        path, = Path(folder).glob('autocad-*.log')
        print(f'run={i}')
        with path.open(errors='replace') as rows:
            report(rows,load_map(Path(folder)/"owners.local"))
