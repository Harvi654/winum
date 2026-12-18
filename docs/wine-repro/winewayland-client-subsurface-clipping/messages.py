"""Summarize Wine inter-thread message replies. Never emit trace text or parameters."""
from collections import defaultdict
from pathlib import Path
import re
import sys

from pause import MASK, prefix

# Wine 11.23 dlls/win32u/message.c and server/protocol.def.
sent = re.compile(r'hwnd (\S+) msg ([0-9a-f]+) \(.*\) wp (\w+) lp (\w+)')
received = re.compile(r'got type [0156] msg [0-9a-f]+ \(.*\) hwnd (\S+) ')
error = re.compile(r'got reply \w+ \(err=(-?\d+)\)')
names = {0x80000007: 'keyboard_LL', 0x80000008: 'mouse_LL',
         0x8000000d: 'swapchain_create', 0x1a: 'settingchange',
         0x310: 'paletteischanging', 0x219: 'devicechange'}


def summarize(lines):
    first = {}
    seen = {}
    sends = {}
    rows = []
    origin = esc = None
    last = 0
    for line in lines:
        if not any(x in line for x in (':keyboard_handle_key ', ':loaddll:', ' got type ',
                                     ':send_inter_thread_message ', ':retrieve_reply ')):
            continue
        match = prefix.match(line)
        if not match:
            continue
        sec, ms, pid, tid, fn, data = match.groups()
        tick = int(sec)*1000 + int(ms)
        if origin is None:
            origin = tick
        now = ((tick-origin + 2**31) & MASK) - 2**31
        last = max(last, now)
        if esc is not None and now > esc + 40500:
            break
        if ':loaddll:' in line and data.startswith('Loaded '):
            first.setdefault(pid, tid)
        elif fn == 'keyboard_handle_key' and re.search(r' key=1 scan=\S+ state=0x1\b', data):
            if esc is None:
                esc, app = now, pid
        elif data.startswith('got type '):
            if m := received.match(data):
                seen[m[1]] = (pid, tid)
        elif esc is not None and pid == app and fn in ('send_inter_thread_message', 'retrieve_reply'):
            m = sent.match(data)
            if not m:
                continue
            hwnd, msg, wp, lp = m.groups()
            key = tid, hwnd, msg, wp, lp
            if fn == 'send_inter_thread_message':
                # Notify/callback sends have no reply. Pair with the latest exact match.
                sends[key] = now
            elif result := error.search(data):
                start = sends.pop(key, None)
                target = None if hwnd in ('(nil)', '0x0', '0') else seen.get(hwnd)
                scope = 'unknown' if not target else 'acad' if target[0] == app else 'other'
                elapsed = now-start if start is not None else None
                rows.append((now-esc, tid, int(msg, 16), hwnd, scope, int(result[1]), elapsed))
    if esc is None:
        print('esc_marker=missing')
        return
    print(f'esc_marker=1 trace_after_ms={min(40000, last-esc)} replies={len(rows)} '
          f'paired={sum(row[-1] is not None for row in rows)} '
          f'status_timeout={sum(row[-2] == 258 for row in rows)}')
    windows, threads = {}, {}
    groups = defaultdict(list)
    for t, tid, msg, hwnd, scope, status, elapsed in rows:
        if not status and (elapsed is None or elapsed < 250):
            continue
        role = 'first_load' if tid == first.get(app) else 'T' + str(threads.setdefault(tid, len(threads)+1))
        alias = 'none' if hwnd in ('(nil)', '0x0', '0') else 'W' + str(windows.setdefault(hwnd, len(windows)+1))
        groups[role, msg, alias, scope, status].append((t, elapsed))
    # Prioritize actual message timeouts over unrelated failures.
    for key in sorted(groups, key=lambda k: (k[4] != 258, -len(groups[k])))[:20]:
        role, msg, alias, scope, status = key
        pairs = groups[key]
        print(f'sender={role} msg={msg:#x} kind={names.get(msg, "other")} '
              f'target={alias} seen_in={scope} status={status & MASK:#x} count={len(pairs)}')
        print('  reply_ms/elapsed_ms=' + ' '.join(f'{t}/{d if d is not None else "?"}' for t, d in pairs[:24]))


if __name__ == '__main__':
    with Path(sys.argv[1]).open(errors='replace') as trace:
        summarize(trace)
