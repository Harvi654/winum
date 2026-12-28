#!/usr/bin/env python3
"""Drags the edges for edge-drag.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N edge-drag.py COMMAND...      COMMAND starts edge-drag.exe in a compositor that runs in the X server :N

Needs xdotool, import (ImageMagick), numpy and PIL. Presses two points inside of the edge and moves 18 points away from the window."""
import io
import os
import subprocess
import sys
import time

import numpy
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases

env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("DRAG "):
        result.line(line)
        continue
    dx, dy, left, top, right, bottom = map(int, line.split()[1:])
    time.sleep(.6)
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    pixels = numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)
    rows, columns = numpy.nonzero(abs(pixels - (0, 0, 200)).max(axis=2) < 12)
    if len(rows):
        x0, x1 = columns.min() - left, columns.max() + right
        y0, y1 = rows.min() - top, rows.max() + bottom
        x = x0 + 1 if dx < 0 else x1 - 1 if dx > 0 else (x0 + x1) // 2
        y = y0 + 1 if dy < 0 else y1 - 1 if dy > 0 else (y0 + y1) // 2
        steps = ["mousemove", str(x - 3 * dx), str(y - 3 * dy), "sleep", ".1", "mousemove", str(x), str(y), "sleep", ".1", "mousedown", "1", "sleep", ".2"]
        for i in range(1, 7):
            steps += ["mousemove", str(x + 3 * i * dx), str(y + 3 * i * dy), "sleep", ".05"]
        subprocess.run(["xdotool"] + steps + ["mouseup", "1"], check=True)
    else:
        result.line("INVALID the window can't be seen")
    time.sleep(.4)
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(result.finish(program.wait()))
