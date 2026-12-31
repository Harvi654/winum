#!/usr/bin/env python3
"""What the window of each case of state-changes.exe asks the compositor for, and what it is told. AI-assisted (Claude), LGPL-2.1-or-later.

   state-changes.py LOG        LOG is what WAYLAND_DEBUG=1 and the program write to stderr

Only the toplevel that the steps are for, and only from the first step to the end. "first" is the size of the first config that was used, 0x0 is
a normal window whose size the program chooses. Prints how many configs came, so that a needless second request can be seen."""
import re
import sys

case, steps, titles, configs, seen = None, False, {}, {}, []
for line in open(sys.argv[1], errors='replace'):
    if m := re.search(r'### (CASE|STEPS|END) (\d+)', line):
        if m[1] == 'STEPS':
            steps, seen = True, []
        if m[1] == 'END':
            sizes = [e[1] for e in seen if e[0] == 'config']
            asked = [e[1] for e in seen if e[0] == 'ask']
            print(f"case {m[2]:>2}: {len(sizes)} configs, first {sizes[0] if sizes else '-'}, last {sizes[-1] if sizes else '-'}; asked: {', '.join(asked) or 'nothing'}")
        if m[1] in ('CASE', 'END'):
            steps = False
        continue
    if m := re.search(r'-> xdg_toplevel@(\d+)\.set_title\("(.*)"\)', line):
        titles[m[1]] = m[2]
    # layered popups have the title too; the owner and the other one are not of interest
    if not (m := re.search(r'xdg_toplevel@(\d+)\.(\w+)\((.*)\)', line)) or not steps:
        continue
    sent = '-> ' in line
    if m[2] == 'set_title' or titles.get(m[1], 'window') != 'window':
        continue
    if sent and m[2] in ('set_maximized', 'unset_maximized', 'set_fullscreen', 'unset_fullscreen', 'set_minimized', 'destroy'):
        seen.append(('ask', m[2]))
    elif not sent and m[2] == 'configure':
        w, h = re.findall(r'\d+', m[3])[:2]
        seen.append(('config', f'{w}x{h}'))
