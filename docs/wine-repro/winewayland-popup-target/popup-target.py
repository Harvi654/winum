#!/usr/bin/env python3
"""The eyes and the hand of popup-target.exe under Wayland: DISPLAY is the X server in which the compositor runs.

   DISPLAY=:N WAYLAND_DISPLAY=... popup-target.py wine popup-target.exe external

AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import os
import subprocess
import sys
import time

import numpy

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from marker import screen

program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
for line in program.stdout:
    line = line.strip()
    if line.startswith("FIND "):
        color = [int(v) for v in line.split()[1:]]
        ys, xs = numpy.nonzero((numpy.abs(screen()[:, :, :3].astype(int) - color) <= 4).all(axis=2))
        if len(xs):
            x, y, w, h = xs.min(), ys.min(), xs.max() + 1 - xs.min(), ys.max() + 1 - ys.min()
            reply = f"{x} {y} {w} {h} {100 * len(xs) // (w * h)}"
        else: reply = "0 0 0 0 0"
    elif line.startswith("CLICK "):
        _, x, y = line.split()
        subprocess.run(["xdotool", "mousemove", x, y, "sleep", "0.15", "click", "1", "sleep", "0.15", "mousemove", "3", "3"], check=True)
        time.sleep(0.1)     # the pointer would be in the next picture
        reply = "done"
    else:
        print(line, flush=True)
        continue
    program.stdin.write(reply + "\n")
    program.stdin.flush()
sys.exit(program.wait())
