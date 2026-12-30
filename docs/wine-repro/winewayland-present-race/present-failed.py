#!/usr/bin/env python3
"""Looks at the window of "present-overlap.exe FILE failed". AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N present-failed.py COMMAND...      COMMAND starts it in a compositor that runs in the X server :N

Needs import (ImageMagick), numpy and PIL."""
import os
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import cases
import marker

BOX = 40, 40, 300, 250      # what the parent shows of the child, in the client area of the window
env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
result = cases.Cases()
for line in program.stdout:
    line = line.rstrip()
    if not line.startswith("LOOK "):
        result.line(line)
        continue
    _, number, color, name = line.split(" ", 3)
    pixels = marker.screen()
    at = marker.origin(pixels)
    if not at:
        result.invalid(int(number), name, "the window wasn't found")
    else:
        box = at[0] + BOX[0], at[1] + BOX[1], BOX[2], BOX[3]
        green, blue = (marker.share(pixels, box, c) for c in ((0, 200, 0), (0, 0, 220)))
        text = f"green {green:.2f}, blue {blue:.2f}"
        if number == "0":
            print(f"{name:55} {text}  OBSERVED, not judged", flush=True)
        else:       # the cursor may be over it
            result.judge(int(number), name, (green if color == "green" else blue) > .99, f"{text}, {color} expected")
    try:
        program.stdin.write("\n")
        program.stdin.flush()
    except BrokenPipeError:
        break
sys.exit(result.finish(program.wait()))
