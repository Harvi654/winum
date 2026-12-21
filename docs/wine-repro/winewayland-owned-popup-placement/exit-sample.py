"""After the watch, sample the launcher child until it exits. No input trace."""
# Leader lookup and sample adapted from clipping pause.py (9b1d0ad).
# AI-assisted (Codex), LGPL-2.1-or-later.
from collections import Counter, deque
import os
from pathlib import Path
import re
import sys
import time

# server/fd.c uses CLOCK_BOOTTIME in ms, debug.c prints the low 32 bits.
MASK = (1 << 32) - 1
HZ = os.sysconf('SC_CLK_TCK')


def ticks():
    return time.clock_gettime_ns(time.CLOCK_BOOTTIME) // 1000000 & MASK


def leader(pid, folder):
    children = Path(f'/proc/{pid}/task/{pid}/children')
    logs = list(folder.glob('autocad-*.log'))
    if not logs:
        return
    # The children file requires CONFIG_PROC_CHILDREN on Linux.
    try:
        candidates = [Path('/proc') / c for c in children.read_text().split()]
    except OSError:
        candidates = Path('/proc').glob('[0-9]*')
    for proc in candidates:
        try:
            if (proc / 'stat').read_text().rsplit(')', 1)[1].split()[1] != str(pid):
                continue
            if not any((proc / 'fd/2').samefile(log) for log in logs):
                continue
            if (proc / 'comm').read_text().strip().lower() == 'acad.exe':
                return proc
            args = (proc / 'cmdline').read_bytes().lower().split(b'\0')
            if any(arg.replace(b'\\', b'/').split(b'/')[-1] == b'acad.exe' for arg in args[:3]):
                return proc
        except OSError:
            continue


def sample(proc):
    stat = (proc / 'stat').read_text().rsplit(')', 1)[1].split()
    try:
        wait = (proc / 'wchan').read_text().strip()
    except OSError:
        wait = 'unknown'
    if not re.fullmatch(r'[A-Za-z_][\w.]{0,62}', wait):
        wait = 'unknown'
    return ticks(), int(stat[11]) + int(stat[12]), stat[0], wait


def monitor(pid, folder, record=False):
    marker = folder / 'watch-finished'
    proc = None
    launcher = Path(f'/proc/{pid}')
    while launcher.exists():
        if proc is None:
            proc = leader(pid, folder)
        if marker.exists():
            break
        if proc and not proc.exists():
            print('exit_leader=ended_before_watch_finish')
            return
        time.sleep(.1 if proc else .4)
    if not marker.exists() or not launcher.exists():
        print('exit_launcher=ended_before_sampling')
        return
    if not proc:
        print('exit_leader=unavailable')
        return
    history = deque(maxlen=1500)
    states = Counter()
    count = 0
    while proc.exists() and launcher.exists():
        try:
            tick, cpu, state, wait = sample(proc)
        except (OSError, IndexError):
            break
        if state == 'Z':
            break
        if not count:
            start = tick
            first = cpu
        last_tick = tick
        last = cpu
        if record:
            history.append(f"{tick} {cpu} {state} {wait}\n")
        states[state, wait] += 1
        count += 1
        time.sleep(.2)
    if history:
        (folder / "leader-samples.txt").write_text("".join(history))
    if count:
        print('post_watch_samples=%d span_ms=%d leader_cpu_ms=%d' %
              (count, (last_tick-start) & MASK, (last-first)*1000//HZ))
        print('leader_states=' + ','.join(f'{a}/{b}={n}' for (a,b),n in states.most_common(5)))
    else:
        print('post_watch_samples=0')


if __name__ == '__main__':
    monitor(int(sys.argv[1]), Path(sys.argv[2]), "--record" in sys.argv)
