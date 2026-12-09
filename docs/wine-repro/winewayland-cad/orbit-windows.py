#!/usr/bin/env python3
"""Summarize window activity in a WINEDEBUG=+timestamp,trace+win,trace+waylanddrv log.

Prints, per second, how many windows were created, shown, hidden, moved,
made layered and destroyed, then the windows that appeared or changed
layering, with their class and extended style. Window titles are never
printed (they can contain drawing names or paths).

Usage: python3 -I orbit-windows.py LOGDIR
"""
import collections
import os
import re
import sys

LINE = re.compile(r'^(\d+)\.\d+:([0-9a-f]+):trace:(win|waylanddrv):(\w+) (.*)')
HEX = re.compile(r'0x[0-9a-f]+|[0-9a-f]{8,16}')

WS_EX_LAYERED, WS_EX_TRANSPARENT, WS_EX_TOOLWINDOW, WS_EX_NOACTIVATE = 0x80000, 0x20, 0x80, 0x8000000
SWP_SHOWWINDOW, SWP_HIDEWINDOW = 0x40, 0x80


def norm(h):
    return '0x%x' % int(h, 16)


def pick_log(logdir):
    best, best_n = None, -1
    for name in os.listdir(logdir):
        path = os.path.join(logdir, name)
        if not os.path.isfile(path):
            continue
        n = 0
        with open(path, errors='replace') as f:
            for line in f:
                if ':trace:waylanddrv:' in line:
                    n += 1
        if n > best_n:
            best, best_n = path, n
    return best, best_n


def exflags(ex):
    out = []
    if ex & WS_EX_LAYERED: out.append('LAYERED')
    if ex & WS_EX_TRANSPARENT: out.append('TRANSPARENT')
    if ex & WS_EX_TOOLWINDOW: out.append('TOOL')
    if ex & WS_EX_NOACTIVATE: out.append('NOACTIVATE')
    return '|'.join(out) or '-'


def main():
    path, n = pick_log(sys.argv[1])
    print('log: %s (%d waylanddrv lines)' % (os.path.basename(path), n))
    per_sec = collections.defaultdict(collections.Counter)
    pending = {}
    info = {}
    events = []
    with open(path, errors='replace') as f:
        for line in f:
            m = LINE.match(line)
            if not m:
                continue
            sec, tid, ch, fn, rest = int(m.group(1)), m.group(2), m.group(3), m.group(4), m.group(5)
            if fn == 'NtUserCreateWindowEx':
                if rest.startswith('ex_style'):
                    ex = int(re.search(r'ex_style (0x[0-9a-f]+|0)', rest).group(1), 16)
                    st = re.search(r', style (0x[0-9a-f]+|0)', rest)
                    cls = re.search(r'class (L"[^"]*"|\S+), ansi', rest)
                    par = re.search(r'parent (\S+),', rest)
                    pending[tid] = (ex, int(st.group(1), 16) if st else 0,
                                    cls.group(1) if cls else '?', par.group(1) if par else '?')
                elif rest.startswith('created window') and tid in pending:
                    h = norm(HEX.search(rest[14:]).group(0))
                    ex, st, cls, par = pending.pop(tid)
                    info[h] = (ex, st, cls, par)
                    per_sec[sec]['create'] += 1
                    if ex & (WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE):
                        events.append((sec, 'create', h))
            elif fn == 'NtUserSetLayeredWindowAttributes':
                h = norm(HEX.search(rest).group(0))
                per_sec[sec]['setlayered'] += 1
                events.append((sec, 'SetLayeredAttr', h))
            elif fn == 'NtUserUpdateLayeredWindow':
                h = norm(HEX.search(rest).group(0))
                per_sec[sec]['updlayered'] += 1
                events.append((sec, 'UpdateLayered', h))
            elif fn == 'WAYLAND_WindowPosChanged':
                h = norm(HEX.search(rest).group(0))
                fl = re.search(r'flags ([0-9a-f]+)\s*$', rest)
                fl = int(fl.group(1), 16) if fl else 0
                per_sec[sec]['poschg'] += 1
                if fl & SWP_SHOWWINDOW:
                    per_sec[sec]['show'] += 1
                    events.append((sec, 'show', h))
                if fl & SWP_HIDEWINDOW:
                    per_sec[sec]['hide'] += 1
                    events.append((sec, 'hide', h))
            elif fn == 'WAYLAND_DestroyWindow':
                h = norm(HEX.search(rest).group(0))
                per_sec[sec]['destroy'] += 1
                if h in info and info[h][0] & (WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW):
                    events.append((sec, 'destroy', h))
            elif fn == 'reconfigure_client' or fn == 'set_client_surface':
                per_sec[sec]['client'] += 1

    keys = ['create', 'show', 'hide', 'poschg', 'setlayered', 'updlayered', 'destroy', 'client']
    print('\nsec   ' + ' '.join('%8s' % k for k in keys))
    secs = sorted(per_sec)
    t0 = secs[0] if secs else 0
    prev = None
    for s in secs:
        if prev is not None and s - prev > 1:
            print('  ... %d s without events' % (s - prev - 1))
        print('%5d ' % (s - t0) + ' '.join('%8d' % per_sec[s][k] for k in keys))
        prev = s

    print('\nwindow events (layered/transparent/tool/noactivate windows, show/hide), repeats folded:')
    last, count, last_t = None, 0, 0

    def flush():
        if last is None:
            return
        s, ev, h = last
        ex, st, cls, par = info.get(h, (0, 0, '?', '?'))
        print('%5d %-15s %-9s ex=%#x(%s) style=%#x parent=%s class=%s x%d' %
              (s - t0, ev, h, ex, exflags(ex), st, par, cls, count))

    for e in events:
        if last and e[1:] == last[1:] and e[0] - last_t <= 1:
            count += 1
            last_t = e[0]
            continue
        flush()
        last, count, last_t = e, 1, e[0]
    flush()


if __name__ == '__main__':
    main()
