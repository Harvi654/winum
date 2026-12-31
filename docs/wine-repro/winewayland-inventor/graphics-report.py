#!/usr/bin/env python3
"""graphics-report.py LOG PROGRAM: which graphics DLLs a program has loaded, from a log with +pid,+loaddll.

Only the names of the DLLs are printed, no path. A native d3d11 or dxgi is DXVK in a prefix of the project, a builtin one with wined3d is
Wine's own. A native d3d12core is vkd3d-proton. "Loaded" isn't "used": Inventor tells which driver is set in its Application Options.
AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import re
import sys

NAMES = ('d3d9', 'd3d10core', 'd3d11', 'd3d12', 'd3d12core', 'dxgi', 'wined3d', 'winevulkan', 'vulkan-1', 'opengl32', 'nvapi64')
LINE = re.compile(r'^(?: *\d+\.\d+:)?([0-9a-f]+):[0-9a-f]+:trace:loaddll:build_module Loaded L"([^"]*)" at [^:]*: (native|builtin)')

if len(sys.argv) != 3:
    sys.exit(__doc__)
program = sys.argv[2].lower()
loaded, processes = {}, []
for line in open(sys.argv[1], errors='replace'):
    if m := LINE.match(line):
        pid, name = m[1], m[2].lower().split('\\')[-1]
        if name == program and pid not in processes:
            processes.append(pid)
        if name.removesuffix('.dll') in NAMES:
            loaded.setdefault(pid, {}).setdefault(name.removesuffix('.dll'), m[3])
if not processes:
    print(f'graphics: {sys.argv[2]} is not in the log')
for pid in processes:
    found = loaded.get(pid, {})
    print(f'graphics of {sys.argv[2]}:', ' '.join(f'{name}={found[name]}' for name in NAMES if name in found) or 'none')
