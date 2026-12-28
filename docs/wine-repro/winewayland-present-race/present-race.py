#!/usr/bin/env python3
"""Looks at the screen for present-race.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N present-race.py COMMAND...      COMMAND starts present-race.exe in a compositor that runs in the X server :N

Needs import (ImageMagick), numpy and PIL."""
import io
import os
import subprocess
import sys

import numpy
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases

env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("CASE "):
        result.line(line)
        continue
    fields = line.split(" ", 7)
    number, left, top, right, bottom, full = map(int, fields[1:7])
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    pixels = numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)
    rows, columns = numpy.nonzero(abs(pixels - (250, 250, 0)).max(axis=2) < 6)
    if not len(rows):
        result.invalid(number, fields[7], "the window can't be seen")
    else:
        y0, x0 = rows.min(), columns.min()
        green = abs(pixels - (0, 200, 0)).max(axis=2) < 12
        inside = int(green[y0 + top:y0 + bottom, x0 + left:x0 + right].sum())
        outside = int(green.sum()) - inside
        missing = (right - left) * (bottom - top) - inside
        result.judge(number, fields[7], outside == 0 and not (full and missing), f"outside={outside} missing={missing}")
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(result.finish(program.wait()))
