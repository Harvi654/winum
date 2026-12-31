#!/usr/bin/env python3
"""Looks whether the window of after-storm.exe is where its last change put it. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N after-storm.py COMMAND...      COMMAND starts it in a compositor that runs in the X server :N"""
import os
import subprocess
import sys
import time

import numpy

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases
import marker

GREEN = (0, 200, 0)
env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()


def look(x, y, width, height):
    pixels = marker.screen()
    at = marker.origin(pixels)
    if not at: return None, "nothing"
    ys, xs = numpy.nonzero(marker.match(pixels, GREEN))
    if not len(xs): return False, "no window"
    seen = int(xs.min()) - at[0], int(ys.min()) - at[1], int(xs.max() - xs.min()) + 1, int(ys.max() - ys.min()) + 1
    full = marker.share(pixels, (at[0] + x, at[1] + y, width, height), GREEN)
    return seen == (x, y, width, height) and full > 0.98, f"seen {seen}, {full:.0%} filled"


for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("CASE "):
        result.line(line)
        continue
    words = line.split()
    number, x, y, width, height = map(int, words[1:6])
    name = f"{number}: {width}x{height} {' '.join(words[6:])}"
    good, seen = look(x, y, width, height)
    if good is None:
        result.invalid(number, name, "the main window isn't seen")
    else:
        if not good:    # only late, or does it stay so?
            time.sleep(2)
            later, again = look(x, y, width, height)
            seen += f", 2 s later {'right' if later else again}"
        result.judge(number, name, good, seen)
    sys.stdout.flush()
    program.stdin.write("\n")
    program.stdin.flush()
sys.exit(result.finish(program.wait()))
