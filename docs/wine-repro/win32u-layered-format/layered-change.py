#!/usr/bin/env python3
"""layered-change.py COMMAND...: runs layered-change.exe and compares nine points with what its picture gives over magenta.
DISPLAY is the X server that shows it. AI-assisted (Claude), LGPL-2.1-or-later."""
import os
import subprocess
import sys

import numpy

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
from cases import Cases
from marker import match, screen

program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
cases = Cases()
points = []
for line in program.stdout:
    line = line.strip()
    if line.startswith("POINT "):
        points.append([int(n) for n in line.split()[1:]])
        continue
    if not line.startswith("LOOK "):
        cases.line(line)
        continue
    _, number, name = line.split(" ", 2)
    pixels = screen()
    ys, xs = numpy.nonzero(match(pixels, (255, 0, 255)))
    size = (int(xs.max() + 1 - xs.min()), int(ys.max() + 1 - ys.min())) if len(xs) else None
    bad = [f"the magenta window is {size}"]
    if size == (620, 500):
        bad = []
        for x, y, *want in points:
            got = [int(n) for n in pixels[ys.min() + y, xs.min() + x][:3]]
            if max(abs(a - b) for a, b in zip(got, want)) > 6: bad.append(f"{x - 100},{y - 60} is {got}, wanted {want}")
    cases.judge(int(number), name, not bad, "; ".join(bad))
    points = []
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(cases.finish(program.wait()))
