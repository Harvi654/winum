#!/usr/bin/env python3
"""Answers ulw-failed.exe with the colors on the screen. AI-assisted (Claude), LGPL-2.1-or-later.

   DISPLAY=:N ulw-failed.py COMMAND...      COMMAND starts it in a compositor that runs in the X server :N"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "common"))
import marker

env = {k: v for k, v in os.environ.items() if k != "DISPLAY"}
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
ended = False
for line in program.stdout:
    line = line.rstrip()
    ended = ended or line.startswith("END ")
    if not line.startswith("PIXELS "):
        print(line, end="" if ", at " in line else "\n", flush=True)
        continue
    pixels = marker.screen()
    at = marker.origin(pixels)
    answer = []
    for point in line.split()[1:]:
        x, y = map(int, point.split(","))
        answer.append("%02x%02x%02x" % tuple(pixels[at[1] + y, at[0] + x]) if at else "none")
    program.stdin.write(" ".join(answer) + "\n")
    program.stdin.flush()
code = program.wait()
if code or not ended:
    print(f"INVALID the program ended with {code}")
    sys.exit(3)
