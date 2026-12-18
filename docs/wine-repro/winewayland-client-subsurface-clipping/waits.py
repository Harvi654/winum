"""Summarize Wine 11.23 waits around one Esc. Keep handles and raw input private."""
from collections import Counter, defaultdict, deque
from pathlib import Path
import re
import sys

from pause import MASK, prefix

WAIT = ('NtWaitForSingleObject', 'NtWaitForMultipleObjects')


def long_waits(history, thread, esc, end, signals):
    """Report whole calls, even when they cross a bin boundary."""
    aliases = {}
    baseline = Counter()
    groups = defaultdict(list)
    for stop, who, fn, start, status, group, limit in history:
        if who != thread or fn == 'order':
            continue
        if esc - 4000 <= stop < esc:
            baseline[group] += 1
        if stop <= esc or start >= end or stop - start < 250:
            continue
        if fn == WAIT[0]:
            mode, handles = 'single', [group.split()[1].rstrip(',')]
        else:
            match = re.fullmatch(r'type ([01]), alertable [01], handles [{]([^}]+)[}]', group)
            if not match:
                continue
            mode = 'any' if match[1] == '1' else 'all'
            handles = match[2].split(', ')
        labels = [str(aliases.setdefault(h, len(aliases)+1)) for h in handles]
        # An attempted signal on the same numeric handle is only a clue.
        hits = sum(any(start <= ts <= stop for ts in signals.get(h, ())) for h in handles)
        groups[group, mode, ','.join(labels), limit, status].append((start-esc, stop-start, hits))
    for (group, mode, labels, limit, status), calls in list(groups.items())[:12]:
        print(f'  mode={mode} slots={labels} limit={limit} result={status:#x} '
              f'pre_calls={baseline[group]} long_calls={len(calls)} '
              f'with_signal={sum(bool(h) for _, _, h in calls)}')
        print('  start_ms/duration_ms=' + ' '.join(f'{a}/{b}' for a, b, _ in calls[:32]))


def summarize(lines, seconds=32):
    # Keep only events ending near the first Esc. Include waits already in flight.
    history = deque()
    signals = defaultdict(list)
    length = seconds * 1000
    stacks = defaultdict(list)
    first_load = {}
    owners = Counter()
    ordering = Counter()
    esc = None
    origin = None
    last = 0
    for line in lines:
        if not any(token in line for token in (':NtWaitFor', ':NtSetEvent ', ':NtReleaseSemaphore ', ':NtReleaseMutant ', ':keyboard_handle_key ',
                    ':create_opengl_swapchain ', ':wayland_restack_client_surfaces ', ':loaddll:')):
            continue
        m = prefix.match(line)
        if not m:
            continue
        sec, ms, pid, tid, fn, data = m.groups()
        tick = int(sec)*1000 + int(ms)
        if origin is None:
            origin = tick
        now = ((tick-origin + 2**31) & MASK) - 2**31
        last = max(last, now)
        thread = pid, tid
        if esc is None:
            while history and history[0][0] < now-4100:
                history.popleft()
        if ':loaddll:' in line and data.startswith('Loaded '):
            first_load.setdefault(pid, thread)
        elif fn == 'keyboard_handle_key' and re.search(r' key=1 scan=\S+ state=0x1\b', data):
            if esc is None:
                esc, app = now, pid
        elif fn == 'create_opengl_swapchain' and data.startswith('toplevel '):
            owners[thread] += 1
        elif fn == 'wayland_restack_client_surfaces' and ' windows=' in data:
            ordering[thread] += 1
            history.append((now, thread, 'order', now, 0, '', ''))
        elif fn in ('NtSetEvent', 'NtReleaseSemaphore', 'NtReleaseMutant'):
            if esc is not None and pid == app and data.startswith('handle '):
                signals[data.split()[1].rstrip(',')].append(now)
        elif fn in WAIT:
            stack = stacks[thread, fn]
            if data.startswith(('handle ', 'type ')):
                # For multi-object waits group by the full ordered handle list.
                group, _, timeout = data.partition(', timeout ')
                limit = 'infinite' if timeout == '(infinite)' else 'finite' if timeout else 'unknown'
                stack.append((now, group, limit))
            elif data.startswith('-> ') and stack:
                start, group, limit = stack.pop()
                if re.fullmatch(r'(?:0x)?[0-9a-f]+', data[3:].strip()) and start <= now:
                    history.append((now, thread, fn, start, int(data[3:], 16), group, limit))
        if esc is not None and now > esc+length+500:
            break

    if esc is None:
        print('esc_marker=missing')
        return
    roles = defaultdict(list)
    if app in first_load:
        roles[first_load[app]].append('first_load')
    for label, counts in [('gl_owner', owners), ('restack', ordering)]:
        candidates = [thread for thread in counts if thread[0] == app]
        if candidates:
            roles[max(candidates, key=counts.get)].append(label)
    print(f'esc_marker=1 threads={len(roles)} trace_after_ms={min(length,last-esc)}')
    for thread, names in roles.items():
        unfinished = sum(len(stacks[thread, fn]) for fn in WAIT)
        print(f'role={"+".join(names)} open_at_cutoff={unfinished}')
        long_waits(history, thread, esc, esc+length, signals)
        for offset in range(-4, seconds, 4):
            if esc + offset*1000 >= last:
                break
            lo = esc + offset*1000
            hi = min(lo+4000, last+1)
            orders = 0
            groups = Counter()
            results = Counter()
            durations = []
            for stop, who, fn, start, status, group, _ in history:
                if who != thread:
                    continue
                if fn == 'order':
                    orders += lo <= stop < hi
                    continue
                if lo <= stop < hi:
                    results[status] += 1
                overlap = min(stop, hi)-max(start, lo)
                if overlap > 0:
                    durations.append(overlap)
                    groups[fn, group, status] += overlap
            top = 'none'
            if groups:
                ((fn, group, status), duration), = groups.most_common(1)
                kind = 'single' if fn == WAIT[0] else 'multi'
                top = f'{kind}/{status:#x}/{duration}ms'
            print(f'  offset_s={offset:+d} returns={sum(results.values())} timeout={results[0x102]} '
                  f'nonzero_ms_calls={len(durations)} sum_ms={sum(durations)} '
                  f'max_slice_ms={max(durations, default=0)} top={top} restacks={orders}')


if __name__ == '__main__':
    path = Path(sys.argv[1])
    if path.is_dir():
        logs = list(path.glob('autocad-*.log'))
        if len(logs) != 1:
            sys.exit('Expected one AutoCAD log in the waits directory.')
        path = logs[0]
    with path.open(errors='replace') as trace:
        summarize(trace)
