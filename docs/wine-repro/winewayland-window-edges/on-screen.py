#!/usr/bin/env python3
"""Moves the mouse for on-screen.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N on-screen.py COMMAND...      COMMAND starts on-screen.exe in a compositor that runs in the X server :N

Needs xdotool, import (ImageMagick), numpy and PIL."""
import io
import os
import subprocess
import sys
import time

import numpy
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases


def find_window():
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    pixels = numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)
    rows, columns = numpy.nonzero(abs(pixels - (0, 0, 200)).max(axis=2) < 12)
    return tuple(map(int, (columns.min(), rows.min(), columns.max(), rows.max()))) if len(rows) else None


env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()
window = None
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("MOUSE "):
        result.line(line)
        continue
    if not window:
        window = find_window()  # the compositor doesn't move it later
    if not window or window[2] - window[0] != 399:
        result.line("INVALID the window can't be seen in full: %s" % (window,))
        window = window or (0, 0, 0, 0)
    x, y = window[0], (window[1] + window[3]) // 2
    steps = []
    for word in line.split()[1:]:
        if word == "outer":
            steps += ["mousemove", str(x + 30), str(y), "sleep", ".05", "mousemove", str(x + 25), str(y + 3)]
        elif word == "inner":
            steps += ["mousemove", str(x + 200), str(y), "sleep", ".05", "mousemove", str(x + 210), str(y)]
        elif word == "away":
            steps += ["mousemove", str(window[2] + 40 if window[2] < 1200 else window[0] - 40), str(y)]
        elif word == "press":
            steps += ["mousedown", "1"]
        elif word == "release":
            steps += ["mouseup", "1"]
        elif word == "right-press":
            steps += ["mousedown", "3"]
        elif word == "right-release":
            steps += ["mouseup", "3"]
        elif word == "wave":
            for i in range(12):
                steps += ["mousemove", str(x + 20 + 5 * (i % 4)), str(y + i), "sleep", ".03"]
        steps += ["sleep", ".15"]
    subprocess.run(["xdotool"] + steps, check=True)
    time.sleep(.2)
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(result.finish(program.wait()))
