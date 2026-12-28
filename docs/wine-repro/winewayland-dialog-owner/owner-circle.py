#!/usr/bin/env python3
"""Looks at the windows of owner-circle.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N owner-circle.py COMMAND...      COMMAND starts owner-circle.exe in a compositor that runs in the X server :N

Needs import (ImageMagick), numpy and PIL."""
import io
import os
import subprocess
import sys

import numpy
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases

FULL, HALF = 200 * 150, 100 * 150
env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("LOOK "):
        result.line(line)
        continue
    _, number, text = line.split(" ", 2)
    alone = text.startswith("green alone ")
    top, name = text.replace("green alone", "alone", 1).split(" ", 1)
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    pixels = numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)
    red, green = (int((abs(pixels - color).max(axis=2) < 12).sum()) for color in ((220, 0, 0), (0, 160, 0)))
    expected = {"red": (FULL, HALF), "green": (HALF, FULL), "alone": (0, FULL)}[top]
    good = all(abs(a - b) <= 200 for a, b in zip((red, green), expected))   # the cursor may be over it
    result.judge(int(number), name, good, f"red {red} ({expected[0]}), green {green} ({expected[1]})")
    try:
        program.stdin.write("\n")
        program.stdin.flush()
    except BrokenPipeError:
        break
sys.exit(result.finish(program.wait()))
