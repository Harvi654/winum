#!/usr/bin/env python3
"""Checks the parents of toplevels in the log of WAYLAND_DEBUG=1. AI-assisted (Claude), LGPL-2.1-or-later.

   owner-stress.py LOG      exit code 1 if a rule of xdg_toplevel.set_parent was broken

The rules: no circle, no parent that is destroyed, and no toplevel is destroyed while it is a parent."""
import re
import sys

parent, alive, bad, count, most = {}, set(), 0, 0, 0
for line in open(sys.argv[1], errors="replace"):
    if m := re.search(r"get_toplevel\(new id xdg_toplevel[@#](\d+)\)", line):
        alive.add(m[1])
        parent.pop(m[1], None)
    elif m := re.search(r"xdg_toplevel[@#](\d+)\.destroy\(\)", line):
        children = [child for child, p in parent.items() if p == m[1]]
        if children:
            print("destroyed with children:", m[1], children)
            bad += 1
        alive.discard(m[1])
        parent.pop(m[1], None)
    elif m := re.search(r"xdg_toplevel[@#](\d+)\.set_parent\((?:nil|xdg_toplevel[@#](\d+))\)", line):
        count += 1
        child, new = m[1], m[2]
        parent.pop(child, None)
        if not new:
            continue
        if new not in alive:
            print("parent is gone:", line.strip())
            bad += 1
        depth, other = 1, new
        while other in parent and other != child:
            other = parent[other]
            depth += 1
        if other == child:
            print("circle:", line.strip())
            bad += 1
        else:
            parent[child] = new
            most = max(most, depth)
    elif re.search(r"wl_display[@#]\d+\.error\(", line):
        print("protocol error:", line.strip())
        bad += 1
print(f"{count} set_parent, longest chain {most}, {bad} bad")
sys.exit(bad != 0)
