#!/usr/bin/env python3
"""Looks at the windows of present-two.exe. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N present-two.py COMMAND...      COMMAND starts it in a compositor that runs in the X server :N

Needs import (ImageMagick), numpy and PIL."""
import os
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases
import marker

env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("LOOK "):
        result.line(line)
        continue
    _, number, x, y, width, height, name = line.split(" ", 6)
    pixels = marker.screen()
    at = marker.origin(pixels)
    if not at or "INVALID" in name:
        result.invalid(int(number), name, "" if at else "the window wasn't found")
    else:
        box = (at[0] + int(x), at[1] + int(y), int(width), int(height))
        blue, green = marker.share(pixels, box, (0, 0, 220)), marker.share(pixels, box, (0, 200, 0))
        result.judge(int(number), name, blue > .98, f"the good image is {'shown' if blue > .98 else 'NOT shown'} (blue {blue:.2f}, green {green:.2f})")
    try:
        program.stdin.write("\n")
        program.stdin.flush()
    except BrokenPipeError:
        break
sys.exit(result.finish(program.wait()))
