#!/usr/bin/env python3
"""Moves the mouse for cursor-clip.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N cursor-clip.py COMMAND...      COMMAND starts "cursor-clip.exe external" in a compositor that runs in the X server :N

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
    return (int(columns.min()), int(rows.min())) if len(rows) else None


env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()
window = None
last = None
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("MOUSE "):
        result.line(line)
        continue
    window = window or find_window()    # the compositor doesn't move it later
    if not window:
        result.line("INVALID the window can't be seen")
        window = (0, 0)
    x, y = (window[i] + int(line.split()[i + 1]) for i in (0, 1))
    last = last or (x, y)
    # KWin drops a step that would leave the area, it doesn't shorten it
    count = max(abs(x - last[0]), abs(y - last[1]), 1)
    steps = []
    for i in range(1, count + 1):
        steps += ["mousemove", str(last[0] + (x - last[0]) * i // count), str(last[1] + (y - last[1]) * i // count), "sleep", ".002"]
    subprocess.run(["xdotool"] + steps, check=True)
    last = (x, y)
    time.sleep(.1)
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(result.finish(program.wait()))
