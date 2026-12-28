#!/usr/bin/env python3
"""Looks at the screen for frame-switch.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N frame-switch.py COMMAND...      COMMAND starts frame-switch.exe in a compositor that runs in the X server :N

Needs import (ImageMagick), numpy and PIL. Prints how many blue points there are left, above, right and below of the green area."""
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


def box(mask):
    rows, columns = numpy.nonzero(mask)
    return (columns.min(), rows.min(), columns.max() + 1, rows.max() + 1) if len(rows) else None


for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("CASE "):
        result.line(line)
        continue
    _, number, side, name = line.split(" ", 3)
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    pixels = numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)
    green = abs(pixels - (0, 200, 0)).max(axis=2) < 12
    inner, outer = box(green), box(green | (abs(pixels - (0, 0, 200)).max(axis=2) < 12))
    if not outer:
        result.invalid(int(number), name, "the window can't be seen")
    elif not inner:
        result.judge(int(number), name, False, "no graphics")
    else:
        sides = [int(v) for v in (inner[0] - outer[0], inner[1] - outer[1], outer[2] - inner[2], outer[3] - inner[3])]
        count = 2 if name.endswith("still") else 4
        right = sides[:count] == [int(side)] * count
        result.judge(int(number), name, right, f"blue={sides} graphics={int(inner[2] - inner[0]), int(inner[3] - inner[1])}")
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(result.finish(program.wait()))
