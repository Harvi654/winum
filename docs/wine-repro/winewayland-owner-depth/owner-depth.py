#!/usr/bin/env python3
"""owner-depth.py LOG: what owner-depth.exe asked the compositor for, from its WAYLAND_DEBUG=1 output.

SPDX-License-Identifier: LGPL-2.1-or-later"""
import re
import sys

wrong = cases = invalid = 0
case, titles, parents, ended = None, {}, {}, False
below, xdg, toplevels, first = {}, {}, {}, None  # subsurface -> parent, xdg_surface -> surface, surface -> toplevel, the last subsurface
for line in open(sys.argv[1], errors='replace'):
    if m := re.match(r'### (parent|below) (\d+)', line):
        case, titles, parents, below, xdg, toplevels, first = (m[1], int(m[2])), {}, {}, {}, {}, {}, None
    elif m := re.search(r'get_subsurface\(new id wl_subsurface[@#]\d+, wl_surface[@#](\d+), wl_surface[@#](\d+)\)', line):
        below[m[1]] = m[2]
        first = m[1]
        toplevels.pop(m[1], None)
    elif m := re.search(r'get_xdg_surface\(new id xdg_surface[@#](\d+), wl_surface[@#](\d+)\)', line):
        xdg[m[1]] = m[2]
        below.pop(m[2], None)
    elif m := re.search(r'xdg_surface[@#](\d+)\.get_toplevel\(new id xdg_toplevel[@#](\d+)\)', line):
        toplevels[xdg.get(m[1])] = m[2]
    elif m := re.search(r'xdg_toplevel[@#](\d+)\.set_title\("(.*)"\)', line):
        titles[m[1]] = m[2]
    elif m := re.search(r'xdg_toplevel[@#](\d+)\.set_parent\((?:xdg_toplevel[@#](\d+)|nil)\)', line):
        parents[m[1]] = m[2]
    elif 'error in client communication' in line or 'wl_display@1.error' in line or 'Error sending request' in line:
        ended = True
    elif line.startswith('### end') and case:
        last = [i for i, title in titles.items() if title == 'last %s %d' % case]
        if case[0] == 'parent':
            what = 'no toplevel' if not last else 'on ' + titles.get(parents.get(last[-1]), 'nothing')
            right = what == 'on window'
        else:
            # the last subsurface is the last window; it is seen only if there is a toplevel at the end
            surface, steps = first, 0
            while surface in below and steps <= len(below):
                surface, steps = below[surface], steps + 1
            what = ('a toplevel of its own' if last else 'on ' + titles.get(toplevels.get(surface), 'a surface without a role, not seen'))
            right = what == 'on window'
        if ended:
            print('%-6s %3d invalid, the connection has ended' % case)
            invalid += 1
            case = None
            continue
        print('%-6s %3d %s %s' % (*case, 'right' if right else 'WRONG', what))
        cases += 1
        wrong += not right
        case = None
print('%d cases, %d wrong, %d invalid' % (cases, wrong, invalid))
if case:
    print('%s %d has not ended' % case)
sys.exit(bool(wrong or invalid or case or not cases))
