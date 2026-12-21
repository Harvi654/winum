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
module = re.compile(r'[\\/](winevulkan|vulkan-1|vk_swiftshader|libegl|libglesv2|opengl32|d3d11|d3d10warp)\.dll"',re.I)
sync_names = {'NtWaitForSingleObject','NtWaitForMultipleObjects','NtSetEvent','NtResetEvent',
              'NtRemoveIoCompletion','NtDelayExecution','RtlWaitOnAddress','NtReleaseSemaphore'}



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
    roles, shutdown, pending = {}, {}, {}
    signals = []
    role_at, modules = {}, defaultdict(set)
    threads, activity, tail = defaultdict(set), defaultdict(Counter), {}
    for line in rows:
        if ':sync:' not in line and ':loaddll:' not in line:
            continue
        if not (p := prefix.match(line)):
            continue
        pid,tid,channel,name,data = p.groups()
        now = round(float(line.split(':',1)[0])*1000)
        if channel == 'loaddll':
            if m := re.fullmatch(r'trial_role=(gpu|renderer|utility|network|crashpad|default|other)',data):
                role_at[pid] = now
                roles[pid] = m[1] if pid not in roles else '?'
            elif data.startswith('Loaded ') and (m := module.search(data)):
                modules[pid].add(m[1].lower())
            elif data == 'trial_shutdown=1':
                shutdown.setdefault(pid,now)
            continue
        if channel != 'sync' or now < start-250:
            continue
        if name == 'NtRemoveIoCompletion':
            creator = pending.pop((pid,tid),None)
            if m := re.fullmatch(r'pipe_creator=([0-9a-f]{1,6})',data):
                pending[pid,tid] = int(m[1],16)
                continue
        c = counts[pid]
        last[pid] = max(now,last.get(pid,now))
        if start <= now <= signal:
            c['during'] += 1
            if roles.get(pid)=='gpu':
                threads[pid].add(tid)
                activity[pid][name if name in sync_names else 'other'] += 1
                tail[pid] = max(now,tail.get(pid,now))
        if abs(now-signal)<=50:
            c['near'] += 1
        if now > signal:
            c['later'] += 1
        if name!='NtRemoveIoCompletion' or not (m := packet.fullmatch(data)):
            continue
        side = 'server' if m[1].endswith('1') else 'client'
        c[side] += 1
        if pid==receiver and tid==worker and now<=signal:
            signals.append((now,side,int(m[2]),int(m[3]),int(m[4],16),creator))
        if int(m[4],16)==broken and now<=signal+250:
            c['broken'] += 1
            packets.append((now,pid,tid,side,int(m[2]),int(m[3]),creator))
    labels = {p:('receiver' if p==receiver else f'P{i}') for i,p in enumerate(counts,1)}
    by_id = {int(pid,16):pid for pid in (*counts,*roles,*shutdown)}
    def info(pid):
        delta = shutdown[pid]-signal if pid in shutdown else '?'
        return f'role={roles.get(pid,"?")} shutdown_vs_signal_ms={delta}'
    def opposite(key):
        pid = by_id.get(key)
        if pid is None:
            return 'creator=?'
        label = labels.setdefault(pid,f'P{len(labels)+1}')
        return f'creator={label} {info(pid)}'
    print(f'receiver_ms={end-start} sync_processes={len(counts)} broken_packets={len(packets)}')
    for pid,c in list(counts.items())[:24]:
        print(f'  {labels[pid]} sync_during={c["during"]} near_50ms={c["near"]} later={c["later"]} '
              f'last_sync_vs_signal_ms={last[pid]-signal} server/client={c["server"]}/{c["client"]} {info(pid)}')
    for pid,role in roles.items():
        if role != 'gpu':
            continue
        label = labels.setdefault(pid,f'P{len(labels)+1}')
        loaded = ','.join(sorted(modules[pid])) or '-'
        frequent = ','.join(f'{k}={v}' for k,v in activity[pid].most_common(4)) or '-'
        delta = tail[pid]-signal if pid in tail else '?'
        print(f'  gpu={label} role_vs_signal_ms={role_at[pid]-signal} modules={loaded} '
              f'threads={len(threads[pid])} last_ms={delta} during={frequent}')
    for now,side,queue,age,code,key in signals[-16:]:
        print(f'  signal_packet_ms={now-signal} side={side} queue_ms={queue} io_ms={age} '
              f'code=0x{code:x} {opposite(key)}')
    for now,pid,tid,side,queue,age,key in sorted(packets,key=lambda row:row[0])[-16:]:
        print(f'  broken={labels[pid]} signal_thread={int(pid==receiver and tid==worker)} side={side} '
              f'vs_signal_ms={now-signal} queue_ms={queue} io_ms={age} {opposite(key)}')


def analyze(path, owners, full=False):
    with path.open(errors='replace') as rows, redirect_stdout(sys.stdout if full else StringIO()):
        items = report(rows,owners)
    matches = [it for it in items if it['count']==1 and 'slowest' in it
               and owners.get(int(it['hwnd'],16))=={('webview2','chrome')}]
    print(f'webview_receivers={len(matches)}')
    for item in matches[:2]:
        with path.open(errors='replace') as rows:
            timeline(rows,item)


if __name__ == '__main__':
    full = sys.argv[1:2]==['--full']
    for i,arg in enumerate(sys.argv[2 if full else 1:],1):
        folder = Path(arg)
        path, = folder.glob('autocad-*.log')
        print(f'run={i}')
        analyze(path,load_map(folder/'owners.local'),full)
