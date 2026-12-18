"""Sample the launcher's acad.exe leader and align it with Wine 11.23 input."""
from collections import Counter
import os
from pathlib import Path
import re
import subprocess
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


def launch(folder, script):
    proc = None
    with (folder / 'leader.tsv').open('w', buffering=1) as stream:
        # launch.sh already writes the app log and tails it to stdout.
        app = subprocess.Popen(['bash', script], stdout=subprocess.DEVNULL)
        while app.poll() is None:
            try:
                if proc is None:
                    proc = leader(app.pid, folder)
                if proc:
                    print(*sample(proc), file=stream)
            except OSError:
                proc = None
            time.sleep(.1 if proc else .4)
        print(ticks(), file=stream)
        return app.returncode


prefix = re.compile(r'\s*(\d+)\.(\d{3}):([\da-f]+):([\da-f]+):trace:\w+:(\w+) (.*)')


def compare(samples, activity, t, end):
    # Attribute CPU tick deltas to the later sample. Bin edges have ~100 ms uncertainty.
    for lo, hi in [(-4, 0), (0, 4), (4, 8), (8, 12)]:
        start, stop = t + lo*1000, min(end, t + hi*1000)
        if start >= stop:
            continue
        selected = [(a, b) for a, b in zip(samples, samples[1:]) if start <= b[0] < stop]
        counts = Counter(name for ts, name in activity if start <= ts < stop)
        cpu = [b[1]-a[1] for a, b in selected]
        ntsync = sum(b[3].startswith('ntsync_schedule') for _, b in selected)
        print(f'  offset_s={lo:+d} span_ms={stop-start} ntsync={ntsync}/{len(cpu)} '
              f'cpu_ms={round(sum(cpu)*1000/HZ) if cpu else "?"} active_samples={sum(x>0 for x in cpu)} '
              f'create_req={counts["request"]} owner_create={counts["create"]} '
              f'queue={counts["queue"]} present={counts["present"]} release={counts["release"]} '
              f'clip={counts["clip"]}')


def report(folder, path, detail=False):
    rows = (folder / 'leader.tsv').read_text().splitlines()
    # Use relative times to tolerate GetTickCount wrapping during the run.
    origin = int(rows[0].split()[0])
    def delta(t):
        return ((t - origin + 2**31) & MASK) - 2**31

    samples = [(delta(int(t)), int(cpu), state, wait) for row in rows
               if len(row.split()) == 4 for t, cpu, state, wait in [row.split()]]
    events, slow, frames, destroys = [], [], [], []
    active, handles, pending = {}, {}, {}
    activity = []
    markers = {'d3dkmt_swapchain_create_remote': 'request', 'create_opengl_swapchain': 'create',
               'd3dkmt_swapchain_queue_present': 'queue', 'present_opengl_swapchain': 'present',
               'd3dkmt_swapchain_release_image': 'release'}
    total = unmapped = 0
    with path.open(errors='replace') as lines:
        for line in lines:
            m = prefix.match(line)
            if not m:
                continue
            sec, ms, pid, tid, fn, data = m.groups()
            t = delta(int(sec) * 1000 + int(ms))
            thread = pid, tid
            if detail and fn in markers and (fn != 'create_opengl_swapchain' or data.startswith('toplevel ')):
                activity.append((t, markers[fn]))
            if detail and data.startswith('remote bounds '):
                activity.append((t, 'clip'))
            if fn == 'keyboard_handle_key' and re.search(r' key=1 scan=\S+ state=0x1\b', data):
                events.append((t, 'Esc'))
            elif fn == 'pointer_handle_button' and 'button=0x110 state=1' in data:
                events.append((t, 'left'))
            elif fn == 'd3dkmt_swapchain_acquire_image':
                if data.startswith('local '):
                    active[thread] = t
                elif data.startswith('returning ') and thread in active:
                    begin = active.pop(thread)
                    total += 1
                    if t - begin >= 100:
                        status = data.split()[1]
                        slow.append((begin, t, status if re.fullmatch(r'(0x)?[0-9a-f]+', status) else '?'))
            elif fn == 'd3dkmt_swapchain_open' and (m := re.match(r'Opened global (\w+) swapchain [^/]+/(\w+) size', data)):
                handles[pid, m[2]] = m[1]
            elif fn == 'd3dkmt_swapchain_destroy' and data.startswith('local '):
                handles.pop((pid, data.split()[1]), None)
                destroys.append(t)
            elif fn == 'd3dkmt_swapchain_queue_present' and (m := re.match(r'local (\w+) index (\w+)', data)):
                chain = handles.get((pid, m[1]))
                if chain:
                    pending[chain, m[2]] = t
                else:
                    unmapped += 1
            elif fn == 'present_opengl_swapchain' and (m := re.match(r'toplevel \S+ global (\w+) index (\w+)', data)):
                begin = pending.pop((m[1], m[2]), None)
                if begin is not None and begin <= t:
                    frames.append((begin, t))

    tail = delta(int(rows[-1])) - samples[-1][0] if samples and len(rows[-1].split()) == 1 else '?'
    print(f'leader_samples={len(samples)} last_sample_to_launcher_exit_ms={tail} '
          f'esc={sum(k == "Esc" for _, k in events)} clicks={sum(k == "left" for _, k in events)} '
          f'acquires={total} slow={len(slow)} pairs={len(frames)} unmapped={unmapped}')
    selected = set()
    for i, (_, key) in enumerate(events):
        if key == 'Esc':
            selected.add(i)
            if i + 1 < len(events):
                selected.add(i + 1)
    if not selected:
        selected.update(range(max(0, len(events)-5), len(events)))
    for i in sorted(selected)[-12:]:
        t, key = events[i]
        end = t + (12000 if detail else 10000)
        if i+1 < len(events):
            end = min(end, events[i+1][0])
        if len(rows[-1].split()) == 1:
            end = min(end, delta(int(rows[-1])))
        if detail:
            print(f'{key} t_ms={t}')
            compare(samples, activity, t, end)
            continue
        window = [s for s in samples if t <= s[0] < end]
        waits = Counter(state if state == 'R' else state + '/' + wait for _, _, state, wait in window)
        cpu = round((window[-1][1] - window[0][1]) * 1000 / HZ) if len(window) >= 2 else '?'
        print(f'{key} t_ms={t} window_ms={end-t} samples={len(window)} cpu_ms={cpu} '
              f'states={",".join(f"{k}={n}" for k,n in waits.most_common(3)) or "?"} '
              f'destroy_entries={sum(t <= x < end for x in destroys)}')
        for label, spans in [('acquire', slow), ('queue_to_present', frames)]:
            overlap = [s for s in spans if s[0] < end and s[1] > t]
            if overlap:
                a, b, *status = max(overlap, key=lambda s: s[1]-s[0])
                print(f'  {label} count={len(overlap)} start_delta_ms={a-t} duration_ms={b-a}',
                      *status)


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == 'compare':
        folder = Path(sys.argv[2])
        paths = list(folder.glob('autocad-*.log'))
        if len(paths) != 1 or not (folder / 'leader.tsv').is_file():
            sys.exit('Expected one AutoCAD log and leader.tsv in the pause directory.')
        report(folder, paths[0], detail=True)
        sys.exit(0)
    mode, directory, source = sys.argv[1:]
    if mode == 'launch':
        sys.exit(launch(Path(directory), source))
    if mode == 'report':
        report(Path(directory), Path(source))
