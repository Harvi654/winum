#!/usr/bin/env python3
"""layered-size.py COMMAND...    runs layered-size.exe in a Wayland compositor inside of an X server

COMMAND ends with "driven". DISPLAY is the X server, WAYLAND_DISPLAY the compositor.
AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""
import io
import os
import subprocess
import sys

from PIL import Image

if len(sys.argv) < 2:
    sys.exit(__doc__)


def move(x, y):
    subprocess.run(['xdotool', 'mousemove', str(x), str(y)], check=True)


def rows():
    shot = subprocess.run(['import', '-window', 'root', 'png:-'], capture_output=True, check=True).stdout
    image = Image.open(io.BytesIO(shot)).convert('RGB')
    kinds = []
    for y in range(100, 720):
        red, green, blue = image.getpixel((402, y))
        kind = ('white' if red > 100 else 'green') if green > 100 else 'below' if blue > 100 else 'dark'
        if not kinds or kinds[-1][0] != kind:
            kinds.append([kind, y - 100, 0])
        kinds[-1][2] = y - 99
    return 'rows: ' + ' '.join(f'{k} {a}-{b}' for k, a, b in kinds)


number, seen = 0, ''
program = subprocess.Popen(sys.argv[1:], stdout=subprocess.PIPE, text=True,
                           env={n: v for n, v in os.environ.items() if n != 'DISPLAY'})
for line in program.stdout:
    words = line.split()
    if words[0] == 'SHOT':
        move(900, 500)
        seen = rows()
    elif words[0] == 'AT':
        x, y = int(words[1]), int(words[2])
        move(900, 500)
        move(x + 1, y)
        move(x, y)
    elif words[0] == 'END':
        number += 1
        print(f'{number:2} {seen} {line[4:].rstrip()}', flush=True)
sys.exit(program.wait())
