#!/usr/bin/env python3
"""layered-no-handles.py COMMAND...    runs layered-no-handles.exe in a Wayland compositor inside of an X server

DISPLAY is the X server, WAYLAND_DISPLAY the compositor. The compositor has to show the program's first window at 0,0.
AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""
import io
import os
import subprocess
import sys
import time

from PIL import Image


def name(pixel):
    red, green, blue = (value > 128 for value in pixel)
    return {(1, 0, 0): 'red', (0, 0, 1): 'blue', (1, 1, 1): 'white', (0, 0, 0): 'black'}.get((red, green, blue), str(pixel))


program = subprocess.Popen(sys.argv[1:], stdout=subprocess.PIPE, text=True,
                           env={n: v for n, v in os.environ.items() if n != 'DISPLAY'})
cases = wrong = 0
for line in program.stdout:
    if not line.startswith('LOOK'):
        continue
    time.sleep(.2)
    shot = subprocess.run(['import', '-window', 'root', 'png:-'], capture_output=True, check=True).stdout
    image = Image.open(io.BytesIO(shot)).convert('RGB')
    picture, new = name(image.getpixel((150, 150))), name(image.getpixel((360, 310)))
    right = (picture, new) == ('red', 'blue')
    cases += 1
    wrong += not right
    print(f'{line[5:].rstrip():42} picture {picture}, new part {new}{"" if right else "  WRONG"}', flush=True)
print(f'{cases} cases, {wrong} wrong')
sys.exit(bool(program.wait() or wrong or not cases))
