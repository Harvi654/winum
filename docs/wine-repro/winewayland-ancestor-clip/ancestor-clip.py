#!/usr/bin/env python3
"""Looks at the screen for ancestor-clip.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N ancestor-clip.py COMMAND...      COMMAND starts ancestor-clip.exe in a compositor that runs in the X server :N

Needs xdotool, import (ImageMagick), numpy and PIL. Prints how many points of the child are missing or wrong where it may be seen, and how many are seen where a parent
or the edge of the window should have cut it.

Without a graphics card what another process draws is black. ANCESTOR_CLIP_BLACK=1 looks for black instead of the pattern then: that shows where the
child is cut, and not whether the right part of the image is seen."""
import io
import os
import subprocess
import sys
import time

import numpy
from PIL import Image


scale = int(os.environ.get("ANCESTOR_CLIP_SCALE", "1"))     # of the compositor


def screen():
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    return numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)[scale // 2::scale, scale // 2::scale]


subprocess.run(["xdotool", "mousemove", "1", "1"], check=True)
time.sleep(.5)
empty = screen().max(axis=2) < 6    # black before the program starts, beside the compositor
env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
bad = cases = 0
black = bool(os.environ.get("ANCESTOR_CLIP_BLACK"))
corner = None
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("CASE "):
        print(line, flush=True)
        continue
    fields = line.split(" ", 11)
    width, height, left, top, right, bottom, x0, y0, x1, y1 = map(int, fields[1:11])
    pixels = screen()
    rows, columns = numpy.nonzero(abs(pixels - (250, 250, 0)).max(axis=2) < 6)
    cases += 1
    # the child may cover the square later, the window stays where it is
    if len(rows) and not corner: corner = columns.min(), rows.min()
    if not corner:
        print(f"{fields[11]:55} the window can't be seen  BAD", flush=True)
        bad += 1
    else:
        # the position in the child of each point of the screen
        y, x = numpy.mgrid[:pixels.shape[0], :pixels.shape[1]]
        x, y = x - corner[0], y - corner[1]
        cx, cy = x - left, y - top
        inside = (cx >= 0) & (cy >= 0) & (x < right) & (y < bottom)
        colour = numpy.stack([cx & 255, cy & 255, 100 + (cx >> 8) * 8 + (cy >> 8) * 32], axis=2)
        drawn = abs(pixels - colour).max(axis=2) < 6
        if black: drawn = (pixels.max(axis=2) < 6) & ~empty
        seen = (x >= x0) & (y >= y0) & (x < x1) & (y < y1)
        # the compositor mixes neighbours when it scales, not to be judged where the pattern starts again
        if scale > 1: drawn |= seen & (((cx + 1 & 255) < 2) | ((cy + 1 & 255) < 2))
        wrong = int((seen & ~drawn).sum())
        # two shades of the pattern may be the colour of the desktop by chance
        over = int((inside & ~seen & drawn).sum())
        over_window = int((inside & ~seen & drawn & ((x >= width) | (y >= height) | (x < 0) | (y < 0))).sum())
        fine = wrong == 0 and over < 50
        bad += not fine
        print(f"{fields[11]:55} wrong={wrong} of {int(seen.sum())}  not cut={over}, {over_window} of them outside of the window{'' if fine else '  BAD'}", flush=True)
    program.stdin.write("\n")
    program.stdin.flush()
code = program.wait()
print(f"{bad} of {cases} bad")
sys.exit(code or bool(bad))
