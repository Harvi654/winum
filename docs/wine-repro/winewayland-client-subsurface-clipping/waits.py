"""Summarize Wine 11.23 waits around one Esc. Keep handles and raw input private."""
from collections import Counter, defaultdict, deque
from pathlib import Path
import re
import sys

from pause import MASK, prefix

WAIT = ('NtWaitForSingleObject', 'NtWaitForMultipleObjects')


def summarize(lines):
    # Keep only events ending near the first Esc. Include waits already in flight.
    history = deque()
    stacks = defaultdict(list)
    first_load = {}
    owners = Counter()
    ordering = Counter()
    esc = None
    origin = None
    last = 0
    for line in lines:
        if not any(token in line for token in (':NtWaitFor', ':keyboard_handle_key ',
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
            history.append((now, thread, 'order', now, 0, ''))
        elif fn in WAIT:
            stack = stacks[thread, fn]
            if data.startswith(('handle ', 'type ')):
                # For multi-object waits group by the full ordered handle list.
                group = data.split(', timeout ')[0]
                stack.append((now, group))
            elif data.startswith('-> ') and stack:
                start, group = stack.pop()
                if re.fullmatch(r'(?:0x)?[0-9a-f]+', data[3:].strip()) and start <= now:
                    history.append((now, thread, fn, start, int(data[3:], 16), group))
        if esc is not None and now > esc+12500:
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
    print(f'esc_marker=1 threads={len(roles)} trace_after_ms={min(12000,last-esc)}')
    for thread, names in roles.items():
        unfinished = sum(len(stacks[thread, fn]) for fn in WAIT)
        print(f'role={"+".join(names)} open_at_cutoff={unfinished}')
        for offset in (-4, 0, 4, 8):
            lo = esc + offset*1000
            hi = lo+4000
            orders = 0
            groups = Counter()
            results = Counter()
            durations = []
            for stop, who, fn, start, status, group in history:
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
    with Path(sys.argv[1]).open(errors='replace') as trace:
        summarize(trace)
