#!/usr/bin/env python3
"""Looks at the screen and clicks for dialog-owner.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N dialog-owner.py COMMAND...      COMMAND starts "dialog-owner.exe external" in a compositor that runs in the X server :N

Needs xdotool, import (ImageMagick), numpy and PIL. For each case it counts the green points of the dialog, clicks the main window low
down where it is blue, and counts again. The pointer of the compositor may cover some points in the first case, so more points after the
click are fine."""
import io
import os
import subprocess
import sys
import time

import numpy
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases


def look():
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    pixels = numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)

    def like(red, green, blue):
        return (abs(pixels - (red, green, blue)).max(axis=2) < 12)
    return int(like(0, 200, 0).sum()), like(0, 0, 200)


env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
full = 0
result = cases.Cases()
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("CASE "):
        result.line(line)
        continue
    time.sleep(.5)
    before, blue = look()
    full = max(full, before)
    _, number, place, name = line.split(" ", 3)
    rows, columns = numpy.nonzero(blue)
    if len(rows):
        # in the middle of a blue place of 21x21 points, as low as there is one
        solid = [(y, x) for y, x in zip(rows[::-97], columns[::-97]) if blue[max(y - 10, 0):y + 11, max(x - 10, 0):x + 11].all()]
        y, x = (solid or [(rows[-1], columns[-1])])[0]
        subprocess.run(["xdotool", "mousemove", str(x), str(y), "sleep", ".1", "click", "1"], check=True)
    time.sleep(.8)
    after = look()[0]
    details = f"before={before * 100 // max(full, 1)}% after={after * 100 // max(full, 1)}%"
    if not before or not len(rows):
        result.invalid(int(number), name, "the dialog or the main window can't be seen before the click")
    else:
        result.judge(int(number), name, after < full if place == "below" else after >= full, details)
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(result.finish(program.wait()))
