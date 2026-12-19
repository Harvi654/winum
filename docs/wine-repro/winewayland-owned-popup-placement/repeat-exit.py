"""Measure around a manual pre-close marker without any Wine input or sync trace."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter, deque
from pathlib import Path
import runpy
import select
import sys
import time

helpers = runpy.run_path(str(Path(__file__).with_name('exit-sample.py')))
leader, sample, hz = (helpers[k] for k in ('leader', 'sample', 'HZ'))


def now():
    return time.monotonic_ns() // 1_000_000


def report(rows, interval):
    if not rows:
        print(f'{interval}_samples=0')
        return
    states = Counter((s, w) for _, _, s, w in rows)
    cpu = (rows[-1][1] - rows[0][1])*1000//hz
    print(f'{interval}_samples={len(rows)} span_ms={rows[-1][0]-rows[0][0]} leader_cpu_ms={cpu} '
          'states=' + ','.join(f'{s}/{w}={n}' for (s,w),n in states.most_common(5)))


def monitor(pid, folder):
    launcher = Path(f'/proc/{pid}')
    proc = marker = ended = None
    recent = deque(maxlen=600)
    start = now()
    print('Work normally. After saving, press Enter here immediately BEFORE closing AutoCAD.', flush=True)
    while launcher.exists():
        t = now()
        if proc is None:
            proc = leader(pid, folder)
        if proc and ended is None:
            try:
                _, cpu, state, wait = sample(proc)
            except (OSError, IndexError, ValueError):
                state = 'Z'
            if state == 'Z':
                ended = t
            else:
                recent.append((t, cpu, state, wait))
        if marker is None and select.select([sys.stdin], [], [], .2)[0]:
            if sys.stdin.readline():
                marker = now()
                print('Close AutoCAD now. Wait for the summary.', flush=True)
            else:
                time.sleep(.2)
        elif marker is not None:
            time.sleep(.2)
    done = now()
    print(f'session_ms={done-start} marker_to_launcher_ms={done-marker if marker is not None else "missing"}')
    if proc:
        print(f'marker_to_leader_end_ms={ended-marker if ended is not None and marker is not None else "unknown"} '
              f'leader_end_to_launcher_ms={done-ended if ended is not None else "unknown"}')
    else:
        print('leader=unavailable')
    if marker is not None:
        report([r for r in recent if r[0] >= marker], 'after_marker')
    else:
        report(recent, 'unmarked_tail')


if __name__ == '__main__':
    monitor(int(sys.argv[1]), Path(sys.argv[2]))
