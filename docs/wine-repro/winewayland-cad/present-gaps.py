#!/usr/bin/env python3
"""Where AutoCAD's Vulkan presents stop under winewayland.

Reads one log written with
  WINEDEBUG=+timestamp,trace+waylanddrv,trace+fps  and  WAYLAND_DEBUG=1
(the log in LOGDIR with the most wayland_client_surface_update lines).

win32u_vkQueuePresentKHR() calls client_surface_update() before the host
vkQueuePresentKHR() and client_surface_present() after it; in winewayland
both leave a trace on the presenting thread (wayland_client_surface_update,
wayland_surface_reconfigure_client). Mesa's attach of a dmabuf buffer
during the host present shows in the WAYLAND_DEBUG lines in between.

Prints per second (Wine timestamps; WAYLAND_DEBUG lines are counted in the
second of the last Wine line before them): client surface updates per
thread, dmabuf attaches, and the longest silences of the presenting
threads with the trace before and after each. Only counts, thread ids and
function names are printed.

Usage: python3 -I present-gaps.py LOGDIR
"""
import collections
import os
import re
import sys

WINE = re.compile(r'^(\d+\.\d+):([0-9a-f]+):trace:(waylanddrv|fps):(\w+)')
DMABUF = re.compile(r'zwp_linux_buffer_params_v1#\d+\.(?:create_immed\(new id|created\(new id) wl_buffer#(\d+)')
SHM = re.compile(r'-> wl_shm_pool#\d+\.create_buffer\(new id wl_buffer#(\d+)')
ATTACH = re.compile(r'-> wl_surface#(\d+)\.attach\(wl_buffer#(\d+)')


def pick_log(logdir):
    best, best_n = None, -1
    for name in os.listdir(logdir):
        path = os.path.join(logdir, name)
        if not os.path.isfile(path):
            continue
        with open(path, errors='replace') as f:
            n = sum(1 for line in f if 'wayland_client_surface_update' in line)
        if n > best_n:
            best, best_n = path, n
    return best, best_n


def main():
    path, n = pick_log(sys.argv[1])
    print('log: %s (%d client surface updates)' % (os.path.basename(path), n))
    kind = {}
    now = None
    per_sec = collections.defaultdict(collections.Counter)
    last = {}                      # tid -> (time, function)
    gaps = collections.defaultdict(list)
    updaters = collections.Counter()
    with open(path, errors='replace') as f:
        for line in f:
            m = WINE.match(line)
            if m:
                t, tid, ch, fn = float(m.group(1)), m.group(2), m.group(3), m.group(4)
                now = t
                s = int(t)
                if fn == 'wayland_client_surface_update':
                    updaters[tid] += 1
                    per_sec[s][('upd', tid)] += 1
                elif ch == 'fps':
                    per_sec[s][('fps', tid)] += 1
                if tid in last:
                    gaps[tid].append((t - last[tid][0], last[tid][0], last[tid][2] + ',' + last[tid][1], fn))
                last[tid] = (t, fn, last[tid][1] if tid in last else '-')
                continue
            if now is None:
                continue
            m = DMABUF.search(line)
            if m:
                kind[m.group(1)] = 'dmabuf'
                continue
            m = SHM.search(line)
            if m:
                kind[m.group(1)] = 'shm'
                continue
            m = ATTACH.search(line)
            if m and kind.get(m.group(2)) == 'dmabuf':
                per_sec[int(now)][('att', m.group(1))] += 1

    presenters = [tid for tid, c in updaters.most_common(4)]
    surfaces = sorted({k[1] for c in per_sec.values() for k in c if k[0] == 'att'}, key=int)[:3]
    print('threads with client surface updates: ' +
          ', '.join('%s (%d)' % (t, updaters[t]) for t in presenters))
    head = 'sec  ' + ''.join(' upd:%-5s' % t for t in presenters) + \
           ''.join(' att#%-4s' % s for s in surfaces)
    print(head)
    secs = sorted(per_sec)
    t0 = secs[0] if secs else 0
    prev = None
    for s in secs:
        c = per_sec[s]
        if not any(c[('upd', t)] for t in presenters) and not any(c[('att', x)] for x in surfaces):
            continue
        if prev is not None and s - prev > 1:
            print('  ... %d s without presents' % (s - prev - 1))
        print('%4d ' % (s - t0) + ''.join(' %9d' % c[('upd', t)] for t in presenters) +
              ''.join(' %8d' % c[('att', x)] for x in surfaces))
        prev = s

    print('\nlongest silences of these threads (s, from sec, last two traces -> next trace):')
    print('  "update,reconfigure_client -> reconfigure_client": inside the host vkQueuePresentKHR (Mesa)')
    print('  "...,reconfigure_client -> update": between presents (the program did not present)')
    for tid in presenters:
        for g, start, before, after in sorted(gaps[tid], reverse=True)[:5]:
            if g < 0.2:
                break
            short = lambda x: x.replace('wayland_client_surface_', '').replace('wayland_surface_', '')
            print('  %s %7.3f  at %4d  %s -> %s' % (tid, g, int(start) - t0,
                                                 ','.join(short(x) for x in before.split(',')), short(after)))


if __name__ == '__main__':
    main()
