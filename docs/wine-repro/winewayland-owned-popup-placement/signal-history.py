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
    for line in rows:
        if not (p := prefix.match(line)) or (p[1],p[2]) != (pid,tid):
            continue
        now = round(float(line.split(':',1)[0])*1000)
        channel,name,data = p[3],p[4],p[5]
        label = name if name in known else ('other_' + channel if channel in ('sync','msg','waylanddrv') else 'other')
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
    if record:
        print(record)
    if largest:
        print(f'  quiet_ms={largest[0]} between={largest[1]}->{largest[2]}')
    print('  frequent=' + (','.join(f'{k}={v}' for k,v in counts.most_common(5)) or '-'))


def analyze(path, owners):
    with path.open(errors='replace') as rows, redirect_stdout(StringIO()):
        items = report(rows,owners)
    matches = [it for it in items if it['count']==1 and it['waits']['longest']>=100
               and owners.get(int(it['hwnd'],16)) == {('webview2','chrome')}]
    print(f'long_webview_receivers={len(matches)}')
    for item in matches[:2]:
        with path.open(errors='replace') as rows:
            history(rows,item)


if __name__ == '__main__':
    for i,arg in enumerate(sys.argv[1:],1):
        folder = Path(arg)
        path, = folder.glob('autocad-*.log')
        print(f'run={i}')
        analyze(path,load_map(folder/'owners.local'))
