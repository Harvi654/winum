"""Follow a unique receiver signal back through the local trace."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, defaultdict, deque
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import re
import sys

from dispatch import load_map
from panel import prefix
from receiver import report
from wait_peer import handle, waits

# Never export names from trace payloads, handle values or process IDs.
known = waits | {
    'NtSetEvent','NtResetEvent','NtCreateEvent','NtOpenEvent','NtReleaseSemaphore',
    'NtRemoveIoCompletion','NtRemoveIoCompletionEx','NtSetIoCompletion',
    'NtSetIoCompletionEx','NtDelayExecution','NtWaitForKeyedEvent','NtReleaseKeyedEvent',
    'NtSignalAndWaitForSingleObject','NtReleaseMutant','NtWaitForAlertByThreadId',
    'NtAlertThreadByThreadId','NtQueryTimerResolution','peek_message','retrieve_reply',
    'RtlWaitOnAddress','RtlWakeAddressSingle','RtlWakeAddressAll','NtAlertMultipleThreadByThreadId',
    'NtCreateSemaphore','NtOpenSemaphore','NtQuerySemaphore','NtQueryEvent','NtPulseEvent',
    'NtCreateMutant','NtOpenMutant','NtQueryMutant','NtCreateTimer','NtOpenTimer','NtSetTimer',
    'NtCancelTimer','NtQueryTimer','NtCreateIoCompletion','NtOpenIoCompletion','NtQueryIoCompletion',
    'NtAddAtom','NtFindAtom','NtQueryInformationAtom','NtSetTimerResolution','NtRequestWaitReplyPort',
    'send_inter_thread_message','NtUserPostMessage','RegisterWindowMessageW',
    'WAYLAND_DestroyWindow','WAYLAND_WindowPosChanged','WAYLAND_WindowPosChanging',
}


def history(rows, item):
    fn,offset,_,_,peer,end = item['slowest']
    if fn != 'NtWaitForSingleObject' or peer.matches != 1:
        print('unique_signal=0')
        return
    signal,action,tid,_ = peer.calls[0]
    pid = item['thread'][0]
    start = item['pickup'] + offset
    prior, tail = deque(maxlen=4), deque(maxlen=6)
    counts, stacks = Counter(), defaultdict(list)
    last = before = largest = None
    longest = 0
    record = None
    gaps, ports = [], []
    pending = None
    covered = paired = unmatched = 0
    for line in rows:
        if not (p := prefix.match(line)) or (p[1],p[2]) != (pid,tid):
            continue
        now = round(float(line.split(':',1)[0])*1000)
        channel,name,data = p[3],p[4],p[5]
        label = name if name in known else ('other_' + channel if channel in ('sync','msg','waylanddrv') else 'other')
        if channel=='sync' and name=='NtRemoveIoCompletion':
            if m := re.fullmatch(r'completion_begin ticks=(-?\d+) infinite=([01])',data):
                label = 'port_begin'
                ticks = int(m[1])
                limit = 'infinite' if m[2]=='1' else 'absolute' if ticks>0 else str(-ticks//10000)
                if pending and now >= start:
                    unmatched += 1
                pending = now,limit
            elif m := re.fullmatch(r'completion_end status=([0-9a-f]+)',data):
                label = 'port_end'
                if now >= start:
                    if pending and now >= pending[0]:
                        at,limit = pending
                        span = now-max(at,start)
                        covered += span
                        paired += 1
                        if span >= 100:
                            ports.append((at-start,now-at,limit,int(m[1],16)))
                    else:
                        unmatched += 1
                pending = None
        if channel=='sync' and name=='RtlWaitOnAddress':
            label += '_end' if data.startswith('returning ') else '_begin'
        if channel=='sync' and name in waits:
            if data.startswith(('handle ','type ')):
                stacks[name].append(now)
                label += '_begin'
            elif re.fullmatch(r'-> (?:0x)?[0-9a-f]+',data):
                label += '_end'
                if stacks[name]:
                    at = stacks[name].pop()
                    if now >= start and now-at > longest:
                        longest = now-at
                        record = f'  wait_record={name} start_vs_receiver_ms={at-start} duration_ms={longest}'
        if now < start:
            prior.append(label)
            last = before = now,label
            continue
        if last:
            gap = now-max(start,last[0])
            if gap >= 500:
                gaps.append((max(start,last[0])-start,gap,last[1],label))
            if not largest or gap > largest[0]:
                largest = gap,last[1],label
        if now == signal and channel=='sync' and name==action and (m := handle.match(data)) and int(m[1],16)==peer.target:
            break
        if now > signal:
            print('signal_replay=missing')
            return
        tail.append(label)
        counts[label] += 1
        last = now,label
    else:
        print('signal_replay=missing')
        return
    print(f'signal={action} receiver_wait_ms={end-start} prior_gap_ms={start-before[0] if before else "?"} '
          f'events_before_signal={sum(counts.values())}')
    print('  prior=' + (','.join(prior) or '-') + ' tail=' + (','.join(tail) or '-'))
    for at,gap,left,right in sorted(sorted(gaps,key=lambda x:-x[1])[:10]):
        print(f'  gap_at_ms={at} length_ms={gap} between={left}->{right}')
    print(f'  port_pairs={paired} overlap_ms={covered} unmatched={unmatched+int(pending is not None)}')
    for at,duration,limit,result in sorted(sorted(ports,key=lambda x:-x[1])[:10]):
        print(f'  port_at_ms={at} duration_ms={duration} requested_ms={limit} status={result:#x}')
    if record:
        print(record)
    if largest:
        print(f'  quiet_ms={largest[0]} between={largest[1]}->{largest[2]}')
    print('  frequent=' + (','.join(f'{k}={v}' for k,v in counts.most_common(5)) or '-'))


def analyze(path, owners, full=False):
    with path.open(errors='replace') as rows, redirect_stdout(sys.stdout if full else StringIO()):
        items = report(rows,owners)
    matches = [it for it in items if it['count']==1 and it['waits']['longest']>=100
               and owners.get(int(it['hwnd'],16)) == {('webview2','chrome')}]
    print(f'long_webview_receivers={len(matches)}')
    for item in matches[:2]:
        with path.open(errors='replace') as rows:
            history(rows,item)


if __name__ == '__main__':
    full = sys.argv[1:2] == ['--full']
    for i,arg in enumerate(sys.argv[2 if full else 1:],1):
        folder = Path(arg)
        path, = folder.glob('autocad-*.log')
        print(f'run={i}')
        analyze(path,load_map(folder/'owners.local'),full)
