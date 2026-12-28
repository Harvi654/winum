#!/usr/bin/env python3
"""Checks the parents of toplevels in the log of WAYLAND_DEBUG=1. AI-assisted (Claude), LGPL-2.1-or-later.

   owner-stress.py LOG [LEAST]      exit code 1 if a rule was broken, 3 if there are less than LEAST (100) set_parent: nothing was tested then

The rules of the protocol: no circle, no parent that is destroyed. A rule of the driver only: no toplevel is destroyed while it is a parent. The compositor
would give its children to its parent then, that is allowed, but the driver wouldn't know."""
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
least = int(sys.argv[2]) if len(sys.argv) > 2 else 100
verdict = "FAILED" if bad else "INVALID, too few" if count < least else "PASSED"
print(f"{count} set_parent, at least {least} needed, longest chain {most}, {bad} bad  {verdict}")
sys.exit(1 if bad else 3 if count < least else 0)
