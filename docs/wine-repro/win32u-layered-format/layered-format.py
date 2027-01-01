#!/usr/bin/env python3
"""layered-format.py COMMAND...: runs layered-format.exe and looks for the four squares of its picture. AI-assisted (Claude), LGPL-2.1-or-later.

DISPLAY is the X server that shows it. Where the picture is and how large depends on the compositor and the emulated mode, so red, green and blue are
looked for: one square each, of the same size, green to the right of red and blue below it. White is then the square that is left."""
import os
import subprocess
import sys

import numpy

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cases import Cases
from marker import match, screen, share


def square(pixels, color):
    ys, xs = numpy.nonzero(match(pixels, color))
    if len(xs) < 100: return None
    x, y, width, height = xs.min(), ys.min(), xs.max() + 1 - xs.min(), ys.max() + 1 - ys.min()
    return (int(x), int(y), int(width), int(height)) if len(xs) > .97 * width * height else None


def near(a, b): return all(abs(i - j) <= 3 for i, j in zip(a, b))


program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
cases = Cases()
for line in program.stdout:
    line = line.strip()
    if not line.startswith("LOOK "):
        cases.line(line)
        continue
    _, number, name = line.split(" ", 2)
    pixels = screen()
    red, green, blue = (square(pixels, c) for c in ((255, 0, 0), (0, 255, 0), (0, 0, 255)))
    good = False
    if red and green and blue:
        x, y, width, height = red
        white = share(pixels, (x + width + 4, y + height + 4, width - 8, height - 8), (255, 255, 255))
        good = near(green, (x + width, y, width, height)) and near(blue, (x, y + height, width, height)) and white > .97
    cases.judge(int(number), name, good, f"red {red} green {green} blue {blue}")
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(cases.finish(program.wait()))
