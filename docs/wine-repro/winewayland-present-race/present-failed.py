#!/usr/bin/env python3
"""Looks at the window of "present-overlap.exe FILE failed". AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N present-failed.py COMMAND...      COMMAND starts it in a compositor that runs in the X server :N

Needs import (ImageMagick), numpy and PIL."""
import io
import os
import subprocess
import sys

import numpy
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases

FULL = 300 * 250        # what the parent shows of the child
env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("LOOK "):
        result.line(line)
        continue
    _, number, color, name = line.split(" ", 3)
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    pixels = numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)
    green, blue = (int((abs(pixels - c).max(axis=2) < 12).sum()) for c in ((0, 200, 0), (0, 0, 220)))
    good = abs((green if color == "green" else blue) - FULL) <= 400     # the cursor may be over it
    text = f"green {green}, blue {blue}"
    if number == "0":
        print(f"{name:55} {text}  OBSERVED, not judged", flush=True)
    else:
        result.judge(int(number), name, good, f"{text}, {color} expected")
    try:
        program.stdin.write("\n")
        program.stdin.flush()
    except BrokenPipeError:
        break
sys.exit(result.finish(program.wait()))
