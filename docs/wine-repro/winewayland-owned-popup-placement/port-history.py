"""Compare explicit completion posts on the signal thread's ports in fast and slow runs."""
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
from wait_peer import handle

packet = re.compile(r'packet_source=(\d+) queue_ms=(\d+) io_ms=(\d+) code=([0-9a-fA-F]+)')
sources = {1:'post', 104:'job_empty', 106:'job_new', 107:'job_exit',
           10:'fd', 11:'fd_pipe_server', 12:'fd_pipe_client',
           20:'async', 21:'async_pipe_server', 22:'async_pipe_client'}
port_arg = re.compile(r'\(?(0x[0-9a-fA-F]+)[, ]')
finish = re.compile(r'completion_end status=([0-9a-fA-F]+)')
post = {'NtSetIoCompletion', 'NtSetIoCompletionEx'}
remove = {'NtRemoveIoCompletion', 'NtRemoveIoCompletionEx'}


def compare(rows, item):
    fn,offset,_,_,peer,end = item['slowest']
    if fn != 'NtWaitForSingleObject' or peer.matches != 1:
        print(f'unique_signal=0 candidates={peer.matches}')
        return
    signal,action,worker,_ = peer.calls[0]
    pid,ui = item['thread']
    start = item['pickup'] + offset
    ports, totals = {}, Counter()
    latest = defaultdict(dict)
    active = {}
    pending = current = None
    samples = []
    packets = deque(maxlen=32)
    arrivals = Counter()
    waited = None
    prior = None
    for line in rows:
        if ':sync:' not in line or not (p := prefix.match(line)) or p[1]!=pid or p[3]!='sync':
            continue
        tid,name,data = p[2],p[4],p[5]
        if name not in post | remove and name!=action:
            continue
        now = round(float(line.split(':',1)[0])*1000)
        if tid==worker and name==action and now==signal and (m := handle.match(data)) and int(m[1],16)==peer.target:
            break
        if name in post | remove and (m := port_arg.match(data)):
            port = int(m[1],16)
            if name in post:
                role = 'ui' if tid==ui else 'worker' if tid==worker else 'peer'
                latest[port][role] = now
                if now >= start:
                    totals[port,role] += 1
                if pending and port==pending['port']:
                    pending['posts'] += 1
            elif tid==worker:
                waited = None
                current = port if name=='NtRemoveIoCompletion' else None
                if now>=start:
                    ports.setdefault(port,len(ports)+1)
                    totals[port,'calls'] += 1
            elif pending and port==pending['port']:
                pending['other_calls'] += 1
            if name=='NtRemoveIoCompletion':
                active[tid] = port
        elif tid==worker and name=='NtRemoveIoCompletion' and (m := packet.fullmatch(data)):
            source = sources.get(int(m[1]),'unknown')
            age = int(m[3]) if source.startswith('async') else '-'
            note = f'source={source} queue_ms={int(m[2])} io_ms={age} code={int(m[4],16):#x}'
            if now < start:
                prior = now,note
            else:
                index = ports.setdefault(current,len(ports)+1) if current is not None else '?'
                arrivals[source] += 1
                packets.append(f'  P{index} packet_at_ms={now-start} waited_ms={waited if waited is not None else "-"} '
                               f'to_signal_ms={signal-now} {note}')
            current = waited = None
        elif name=='NtRemoveIoCompletion' and data.startswith('completion_begin '):
            if tid==worker:
                pending = dict(at=now,port=current,posts=0,other_calls=0)
        elif name=='NtRemoveIoCompletion' and (m := finish.fullmatch(data)):
            port = active.pop(tid,None)
            if tid==worker:
                if pending and now>=start and now>=pending['at']:
                    port = pending['port']
                    if port is not None:
                        ports.setdefault(port,len(ports)+1)
                        pending['last'] = {role:now-at for role,at in latest[port].items()}
                    samples.append((now,int(m[1],16),pending))
                if pending and int(m[1],16)==0:
                    waited = now-pending['at']
                else:
                    current = waited = None
                pending = None
            elif pending and port is not None and port==pending['port'] and int(m[1],16)==0:
                pending['other_success'] = pending.get('other_success',0)+1
    else:
        print('signal_replay=missing')
        return
    print(f'receiver_ms={end-start} pairs={len(samples)} ports={len(ports)}')
    for port,index in list(ports.items())[:8]:
        print(f'  P{index} removes={totals[port,"calls"]} posts_ui/worker/peer=' +
              '/'.join(str(totals[port,r]) for r in ('ui','worker','peer')))
    if prior:
        print(f'  prior_packet_ms={prior[0]-start} {prior[1]}')
    print(f'  packets={sum(arrivals.values())} shown={len(packets)}')
    for note in packets:
        print(note)
    # Keep the last wake even if it is shorter than all preceding waits.
    for now,status,w in samples[-12:]:
        index = ports.get(w['port'],'?')
        print(f'  P{index} at_ms={w["at"]-start} duration_ms={now-w["at"]} status={status:#x} '
              f'to_signal_ms={signal-now} posts_in_wait={w["posts"]} '
              f'other_removes/returns_ok={w["other_calls"]}/{w.get("other_success",0)} '
              'last_post_age_ms_ui/worker/peer=' +
              '/'.join(str(w.get('last',{}).get(r,'?')) for r in ('ui','worker','peer')))


def analyze(path, owners, full=False):
    with path.open(errors='replace') as rows, redirect_stdout(sys.stdout if full else StringIO()):
        items = report(rows,owners)
    matches = [it for it in items if it['count']==1 and 'slowest' in it
               and owners.get(int(it['hwnd'],16))=={('webview2','chrome')}]
    print(f'webview_receivers={len(matches)}')
    for item in matches[:2]:
        with path.open(errors='replace') as rows:
            compare(rows,item)


if __name__ == '__main__':
    full = sys.argv[1:2] == ['--full']
    for i,arg in enumerate(sys.argv[2 if full else 1:],1):
        folder = Path(arg)
        path, = folder.glob('autocad-*.log')
        print(f'run={i}')
        analyze(path,load_map(folder/'owners.local'),full)
