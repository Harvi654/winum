#!/usr/bin/env python3
"""Reads the log of cursor-order.exe with WAYLAND_DEBUG=1. AI-assisted (Claude), LGPL-2.1-or-later.

   cursor-order.py LOG      exit code 1 if an old cursor stayed, 3 if there are less than 10 checks with the pointer in the window"""
import re
import sys

inside, cursor, good, bad = False, None, 0, 0
for line in open(sys.argv[1], errors="replace"):
    if re.search(r"wl_pointer[@#]\d+\.enter\(", line):
        inside, cursor = True, None
    elif re.search(r"wl_pointer[@#]\d+\.leave\(", line):
        inside = False
    elif m := re.search(r"wl_pointer[@#]\d+\.set_cursor\(\d+, [^,]+, (\d+), (\d+)\)", line):
        cursor = int(m[1])
    elif m := re.match(r"CHECK (\d+)", line):
        if not inside or cursor not in (3, 9):
            continue
        good, bad = good + (cursor == int(m[1])), bad + (cursor != int(m[1]))
print(f"{good + bad} checks with the pointer in the window, the cursor was an old one in {bad}")
if good + bad < 10:
    print("INVALID, less than 10")
    sys.exit(3)
sys.exit(1 if bad else 0)
