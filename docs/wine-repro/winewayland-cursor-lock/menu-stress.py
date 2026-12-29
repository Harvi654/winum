#!/usr/bin/env python3
"""Moves the mouse while menu-stress.exe opens menus. AI-assisted (Claude), original code; LGPL-2.1-or-later.

  menu-stress.py COMMAND...    DISPLAY is the X server of 1280x800 that the compositor runs in, WAYLAND_DISPLAY the compositor

Exit code 0 if the program came to its end, 1 if it hung.
"""
import os
import random
import subprocess
import sys
import time

if len(sys.argv) < 2:
    sys.exit(__doc__)
program = subprocess.Popen(sys.argv[1:], stdout=subprocess.PIPE, text=True, env={n: v for n, v in os.environ.items() if n != "DISPLAY"})
moves = 0
while program.poll() is None:
    # inside of the part of the menu that is drawn, so that the pointer enters every new window
    subprocess.run(["xdotool", "mousemove", str(random.randrange(500, 780)), str(random.randrange(280, 520))], check=True)
    moves += 1
    time.sleep(0.008)
out = program.stdout.read().strip()
print(f"{out}, {moves} moves")
sys.exit(0 if out.startswith("done") and moves > 50 else 1)
