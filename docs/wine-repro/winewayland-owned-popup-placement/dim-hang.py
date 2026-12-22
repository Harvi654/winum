"""Sample an active trial without input, debugger attachment or application memory."""
# AI-assisted (Codex), LGPL-2.1-or-later.
from collections import Counter
import os
from pathlib import Path
import re
import sys
import time


def find_acad(root):
    matches = []
    for proc in root.glob('[0-9]*'):
        try:
            if proc.stat().st_uid != os.getuid():
                continue
            if (proc / "comm").read_bytes().strip().lower() != b"acad.exe":
                args = (proc / "cmdline").read_bytes().lower().split(b"\0")[:3]
                if not any(arg.replace(b"\\", b"/").split(b"/")[-1] == b"acad.exe" for arg in args):
                    continue
            if b'WINEPREFIX=/mnt/nvme/acad-wl' in (proc / 'environ').read_bytes().split(b'\0'):
                matches.append(proc)
        except OSError:
            continue
    return matches


def snapshot(proc):
    result = {}
    for task in (proc / 'task').glob('[0-9]*'):
        try:
            fields = (task / 'stat').read_bytes().rsplit(b')', 1)[1].split()
            cpu = int(fields[11]) + int(fields[12])
        except (OSError, ValueError, IndexError):
            continue
        try:
            wait = (task / 'wchan').read_text().strip()
        except OSError:
            wait = ''
        if not re.fullmatch(r'[A-Za-z_][\w.]{0,62}', wait):
            wait = 'unknown'
        result[(task.name, fields[19])] = cpu, fields[0].decode() + '/' + wait
    return result


def main():
    matches = find_acad(Path('/proc'))
    if len(matches) != 1:
        sys.exit(f'acad_matches={len(matches)} expected=1')
    proc, = matches
    start = time.monotonic()
    initial = snapshot(proc)
    leader = next((key for key in initial if key[0] == proc.name), None)
    if leader is None:
        sys.exit('leader unavailable')
    states = Counter()
    for _ in range(20):
        time.sleep(0.25)
        current = snapshot(proc)
        if leader not in current:
            sys.exit('leader exited or inaccessible')
        states[current[leader][1]] += 1
    elapsed = round(1000 * (time.monotonic() - start))
    cpu = {k: round(1000 * (current[k][0] - initial[k][0]) / os.sysconf('SC_CLK_TCK'))
           for k in current.keys() & initial.keys()}
    print(f'span_ms={elapsed} stable_threads={len(cpu)} leader_cpu_ms={cpu[leader]} '
          f'busiest_cpu_ms={max(cpu.values())} total_cpu_ms={sum(cpu.values())}')
    print('leader_samples=' + ','.join(f'{key}={n}' for key, n in states.most_common()))


if __name__ == '__main__':
    main()
