"""Correlate WebView2 sync activity with a receiver signal without exporting IDs."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import re
import sys

from dispatch import load_map
from panel import prefix
from receiver import report

packet = re.compile(r'packet_source=(11|12|21|22) queue_ms=(\d+) io_ms=(\d+) code=([0-9a-fA-F]+)')
broken = 0xc000014b


def timeline(rows, item):
    fn,offset,_,_,peer,end = item['slowest']
    if fn != 'NtWaitForSingleObject' or peer.matches != 1:
        print('unique_signal=0')
        return
    signal,_,worker,_ = peer.calls[0]
    receiver = item['thread'][0]
    start = item['pickup']+offset
    counts = defaultdict(Counter)
    last = {}
    packets = []
    for line in rows:
        if ':sync:' not in line or not (p := prefix.match(line)) or p[3]!='sync':
            continue
        pid,tid,name,data = p.groups()[0],p[2],p[4],p[5]
        now = round(float(line.split(':',1)[0])*1000)
        if now < start-250:
            continue
        c = counts[pid]
        last[pid] = max(now,last.get(pid,now))
        if start <= now <= signal:
            c['during'] += 1
        if abs(now-signal)<=50:
            c['near'] += 1
        if now > signal:
            c['later'] += 1
        if name!='NtRemoveIoCompletion' or not (m := packet.fullmatch(data)):
            continue
        side = 'server' if m[1].endswith('1') else 'client'
        c[side] += 1
        if int(m[4],16)==broken and now<=signal+250:
            c['broken'] += 1
            packets.append((now,pid,tid,side,int(m[2]),int(m[3])))
    labels = {p:('receiver' if p==receiver else f'P{i}') for i,p in enumerate(counts,1)}
    print(f'receiver_ms={end-start} sync_processes={len(counts)} broken_packets={len(packets)}')
    for pid,c in list(counts.items())[:24]:
        print(f'  {labels[pid]} sync_during={c["during"]} near_50ms={c["near"]} later={c["later"]} '
              f'last_sync_vs_signal_ms={last[pid]-signal} server/client={c["server"]}/{c["client"]}')
    for now,pid,tid,side,queue,age in sorted(packets)[-16:]:
        print(f'  broken={labels[pid]} signal_thread={int(pid==receiver and tid==worker)} side={side} '
              f'vs_signal_ms={now-signal} queue_ms={queue} io_ms={age}')


def analyze(path, owners):
    with path.open(errors='replace') as rows, redirect_stdout(StringIO()):
        items = report(rows,owners)
    matches = [it for it in items if it['count']==1 and 'slowest' in it
               and owners.get(int(it['hwnd'],16))=={('webview2','chrome')}]
    print(f'webview_receivers={len(matches)}')
    for item in matches[:2]:
        with path.open(errors='replace') as rows:
            timeline(rows,item)


if __name__ == '__main__':
    for i,arg in enumerate(sys.argv[1:],1):
        folder = Path(arg)
        path, = folder.glob('autocad-*.log')
        print(f'run={i}')
        analyze(path,load_map(folder/'owners.local'))
