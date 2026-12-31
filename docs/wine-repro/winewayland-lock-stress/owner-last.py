#!/usr/bin/env python3
"""owner-last.py LOG: compares the last owner of each round of owner-last.exe with the last parent that the compositor was told.
AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import re
import sys

titles, parent, rounds, wrong, lost = {}, {}, 0, 0, 0
for line in open(sys.argv[1], errors='replace'):
    if m := re.search(r'xdg_toplevel[@#](\d+)\.set_title\("(.*)"\)', line):
        titles[m[1]] = m[2]
    elif m := re.search(r'xdg_toplevel[@#](\d+)\.set_parent\((?:xdg_toplevel[@#](\d+)|nil)\)', line):
        parent[titles.get(m[1])] = titles.get(m[2])
    elif m := re.match(r'### round (\d+) owner (\d+) messages (\d+) (\d+)', line):
        rounds += 1
        lost += m[3] != m[4]
        if parent.get('dialog') != f'owner {m[2]}':
            wrong += 1
            print(f'round {m[1]}: the owner is owner {m[2]}, the compositor knows {parent.get("dialog")}')
print(f'{rounds} rounds, {wrong} with a wrong owner at the end, {lost} with messages missing')
sys.exit(bool(wrong or lost or not rounds))
