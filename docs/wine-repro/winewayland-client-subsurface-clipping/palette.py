"""Review palette traffic across a saved messages run without printing raw identifiers."""
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

from messages import error, received, sent
from pause import MASK, prefix


def summarize(lines):
    first = {}
    seen = defaultdict(set)
    browser = set()
    sends = {}
    rows = []
    origin = esc = None
    for line in lines:
        if not any(token in line for token in (':keyboard_handle_key ', ':loaddll:', ' got type ',
                                               ' msg 310 ', ' msg 30f ')):
            continue
        m = prefix.match(line)
        if not m:
            continue
        sec, ms, pid, tid, fn, data = m.groups()
        tick = int(sec)*1000 + int(ms)
        if origin is None:
            origin = tick
        now = ((tick-origin + 2**31) & MASK) - 2**31
        if ':loaddll:' in line and data.startswith('Loaded '):
            first.setdefault(pid, tid)
            if re.search(r'[\\/]msedgewebview2\.exe" at ', data, re.I):
                browser.add(pid)
        elif fn == 'keyboard_handle_key' and re.search(r' key=1 scan=\S+ state=0x1\b', data):
            if esc is None:
                esc, app = now, pid
        elif m := received.match(data):
            if re.fullmatch(r'(?:0x)?[0-9a-f]+', m[1]):
                seen[int(m[1], 16)].add(pid)
        elif fn in ('send_inter_thread_message', 'retrieve_reply'):
            m = sent.match(data)
            if not m or m[2] not in ('310', '30f') or not re.fullmatch(r'(?:0x)?[0-9a-f]+', m[1]):
                continue
            key = pid, tid, m.groups()
            if fn == 'send_inter_thread_message':
                sends[key] = now
            elif result := error.search(data):
                start = sends.pop(key, None)
                rows.append((pid, tid, now, start, m[2], int(m[1], 16), int(m[3], 16), int(result[1])))
    if esc is None:
        print('esc_marker=missing')
        return
    targets = {}
    phases = defaultdict(Counter)
    details = defaultdict(Counter)
    sources = defaultdict(set)
    slow = []
    for pid, tid, stop, start, msg, hwnd, wp, status in rows:
        if pid != app:
            continue
        phase = 'before' if stop < esc else 'first10' if stop < esc+10000 else 'later'
        c = phases[phase]
        if msg == '30f':
            c['query'] += 1
            continue
        c['replies'] += 1
        if start is not None:
            c['paired'] += 1
        if status != 258:
            continue
        c['timeout'] += 1
        if start is not None:
            c['timeout_ms'] += stop-start
        sources[phase].add(wp)
        c['startup_thread'] += tid == first.get(pid)
        details[hwnd][phase] += 1
        slow.append((phase, hwnd))
    # Assign the Esc targets first even if the same handle timed out earlier.
    for phase, hwnd in sorted(slow, key=lambda x: x[0] != 'first10'):
        targets.setdefault(hwnd, len(targets)+1)
    for phase in ('before', 'first10', 'later'):
        c = phases[phase]
        print(f'{phase} query_replies={c["query"]} palette_replies={c["replies"]} paired={c["paired"]} '
              f'timeouts={c["timeout"]} timeout_ms={c["timeout_ms"]} '
              f'startup_timeouts={c["startup_thread"]} distinct_wparam={len(sources[phase])}')
    print(f'targets={len(targets)}')
    for hwnd, alias in list(targets.items())[:12]:
        scopes = sorted({'acad' if pid == app else 'webview' if pid in browser else 'other'
                         for pid in seen[hwnd]})
        c = details[hwnd]
        print(f'W{alias} before={c["before"]} first10={c["first10"]} later={c["later"]} '
              f'dequeued_in={",".join(scopes) or "unknown"}')


if __name__ == '__main__':
    logs = list(Path(sys.argv[1]).glob('autocad-*.log'))
    if len(logs) != 1:
        sys.exit('Expected one AutoCAD log in the messages directory.')
    with logs[0].open(errors='replace') as trace:
        summarize(trace)
