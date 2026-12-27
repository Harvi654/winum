#!/usr/bin/env python3
"""Looks at the screen for "child-order.exe external". AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N child-order.py COMMAND...      COMMAND starts it in a compositor that runs in the X server :N, at scale 1

Needs import (ImageMagick), numpy and PIL. The main window has a mark of 12x12 points in its corner, from there the points are counted.
CHILD_ORDER_BLACK=cyan takes black for the window of the other process: without a graphics card its place can be seen, but not its contents."""
import io
import os
import subprocess
import sys

import numpy
from PIL import Image

COLORS = {"blue": (0, 0, 200), "green": (0, 200, 0), "red": (200, 0, 0), "cyan": (0, 200, 200), "yellow": (200, 200, 0),
          "pink": (200, 0, 200), "orange": (250, 120, 0), "mark": (120, 60, 200)}


def name(pixel):
    if max(pixel) == 0 and os.environ.get("CHILD_ORDER_BLACK"):
        return os.environ["CHILD_ORDER_BLACK"]
    for color, value in COLORS.items():
        if max(abs(int(p) - v) for p, v in zip(pixel, value)) < 10:
            return color
    return "%02x%02x%02x" % tuple(pixel)


env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("LOOK "):
        print(line, flush=True)
        continue
    title, *points = line[5:].split("|")
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    pixels = numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)
    rows, columns = numpy.nonzero(abs(pixels - COLORS["mark"]).max(axis=2) < 10)
    if len(rows) != 144:
        print(f"INVALID {title}: the mark has {len(rows)} points", flush=True)
        program.kill()
        sys.exit(2)
    wrong = []
    for point in points:
        x, y, wanted = point.split(",")
        seen = name(pixels[rows.min() + int(y), columns.min() + int(x)])
        if seen != wanted:
            wrong.append(f"{x},{y}:{seen}-not-{wanted}")
    print(f"{title:46} {'DIFFERS ' + ' '.join(wrong) if wrong else 'ok'}", flush=True)
    program.stdin.write(f"{len(wrong)}\n")
    program.stdin.flush()
sys.exit(program.wait())
