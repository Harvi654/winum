#!/usr/bin/env python3
"""Per-second Wayland traffic of the surfaces that show Vulkan frames.

Reads WAYLAND_DEBUG=1 (client side) output from the logs in LOGDIR (the
log with the most wl_surface requests is used) and prints, per second:
for each surface that had a dmabuf (Vulkan) buffer attached, how many
buffers were attached, how many commits and frame callbacks were sent
and how many frame callbacks the compositor answered; and the commits
of all other surfaces together. Nothing but object numbers and counts is
printed.

Usage: python3 -I wl-commits.py LOGDIR
"""
import collections
import os
import re
import sys

TS = re.compile(r'^\[(?:(\d+):(\d+):(\d+)\.\d+|(\d+)\.\d+)\]')
REQ = re.compile(r'-> wl_surface#(\d+)\.(attach|commit|frame)\((?:wl_buffer#(\d+)|new id wl_callback#(\d+))?')
DMABUF = re.compile(r'-> zwp_linux_buffer_params_v1#\d+\.create_immed\(new id wl_buffer#(\d+), (\d+), (\d+)')
DMABUF_EV = re.compile(r'zwp_linux_buffer_params_v1#\d+\.created\(new id wl_buffer#(\d+)\)')
SHM = re.compile(r'-> wl_shm_pool#\d+\.create_buffer\(new id wl_buffer#(\d+)')
DONE = re.compile(r'wl_callback#(\d+)\.done\(')


def seconds(m):
    if m.group(4) is not None:
        return int(m.group(4)) // 1000  # older libwayland: milliseconds
    return int(m.group(1)) * 3600 + int(m.group(2)) * 60 + int(m.group(3))


def pick_log(logdir):
    best, best_n = None, -1
    for name in os.listdir(logdir):
        path = os.path.join(logdir, name)
        if not os.path.isfile(path):
            continue
        with open(path, errors='replace') as f:
            n = sum(1 for line in f if '-> wl_surface#' in line)
        if n > best_n:
            best, best_n = path, n
    return best, best_n


def main():
    path, n = pick_log(sys.argv[1])
    print('log: %s (%d wl_surface requests)' % (os.path.basename(path), n))
    kind = {}          # wl_buffer id -> 'dmabuf' / 'shm'
    dmabuf_size = {}
    cb_surface = {}    # wl_callback id -> wl_surface id
    vk_surfaces = set()
    sec = collections.defaultdict(collections.Counter)
    with open(path, errors='replace') as f:
        for line in f:
            t = TS.match(line)
            if not t:
                continue
            s = seconds(t)
            m = REQ.search(line)
            if m:
                surf, op = m.group(1), m.group(2)
                if op == 'attach':
                    buf = m.group(3)
                    if buf and kind.get(buf) == 'dmabuf':
                        vk_surfaces.add(surf)
                        sec[s][(surf, 'attach')] += 1
                    else:
                        sec[s][(surf, 'attach_other')] += 1
                elif op == 'commit':
                    sec[s][(surf, 'commit')] += 1
                elif op == 'frame' and m.group(4):
                    cb_surface[m.group(4)] = surf
                    sec[s][(surf, 'frame')] += 1
                continue
            m = DMABUF.search(line)
            if m:
                kind[m.group(1)] = 'dmabuf'
                dmabuf_size[m.group(1)] = '%sx%s' % (m.group(2), m.group(3))
                continue
            m = DMABUF_EV.search(line)
            if m:
                kind[m.group(1)] = 'dmabuf'
                continue
            m = SHM.search(line)
            if m:
                kind[m.group(1)] = 'shm'
                continue
            m = DONE.search(line)
            if m and m.group(1) in cb_surface:
                sec[s][(cb_surface.pop(m.group(1)), 'done')] += 1

    vk = sorted(vk_surfaces, key=int)[:3]
    sizes = sorted(set(dmabuf_size.values()))
    print('surfaces with dmabuf buffers: %s; dmabuf sizes: %s' % (', '.join(vk) or 'none', ', '.join(sizes[:6])))
    head = 'sec  ' + ''.join('  #%-5s att com frm done' % v for v in vk) + '   other commits'
    print(head)
    secs = sorted(sec)
    t0 = secs[0] if secs else 0
    prev = None
    for s in secs:
        if prev is not None and s - prev > 1:
            print('  ... %d s without wl_surface traffic' % (s - prev - 1))
        c = sec[s]
        cols = ''.join('  %6s%3d %3d %3d %4d' % ('', c[(v, 'attach')], c[(v, 'commit')], c[(v, 'frame')],
                                                  c[(v, 'done')]) for v in vk)
        other = sum(n for (surf, op), n in c.items() if op == 'commit' and surf not in vk)
        print('%4d %s   %5d' % (s - t0, cols, other))
        prev = s


if __name__ == '__main__':
    main()
