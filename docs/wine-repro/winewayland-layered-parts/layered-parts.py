#!/usr/bin/env python3
"""layered-parts.py COMMAND...    runs layered-parts.exe in a Wayland compositor inside of an X server

COMMAND is "wine layered-parts.exe driven [FROM TO]". DISPLAY is the X server, WAYLAND_DISPLAY the compositor. The output has the
form of the one on Windows. Exit code 3 and INVALID if a case is missing, comes twice or a point of it wasn't measured.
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


def kind(color):
    return 'g' if color == (0, 255, 0) else '-' if color == (0, 0, 160) else '?%02x%02x%02x' % color


program = subprocess.Popen(sys.argv[1:], stdout=subprocess.PIPE, text=True, env={n: v for n, v in os.environ.items() if n != 'DISPLAY'})
expected, done, case, points, colors, mouse, problems, finished = [], [], 0, [], [], [], [], False
for line in program.stdout:
    words = line.split()
    if not words:
        continue
    if words[0] == 'CASES':
        expected = list(range(int(words[1]), int(words[2]) + 1))
        print(line.rstrip(), flush=True)
    elif words[0] == 'SHOT':
        move(900, 500)
        case, points, mouse = int(words[1]), [tuple(map(int, w.split(','))) for w in words[2:]], []
        shot = subprocess.run(['import', '-window', 'root', 'png:-'], capture_output=True, check=True).stdout
        image = Image.open(io.BytesIO(shot)).convert('RGB')
        colors = [kind(image.getpixel(point)) for point in points]
    elif words[0] == 'AT':
        move(900, 500)
        move(words[1], words[2])
    elif words[0] == 'MOUSE':
        mouse.append(words[1])
    elif words[0] == 'END':
        if int(words[1]) != case or len(mouse) != len(points) or case in done:
            problems.append(f'case {words[1]}')
        done.append(case)
        seen = ' '.join(f'{x - 400},{y - 100} {c}{m}' for (x, y), c, m in zip(points, colors, mouse))
        print(f'{case:2} | {seen} {line.split(" ", 2)[2].rstrip()}', flush=True)
    elif words[0] == 'DONE':
        finished = True
code = program.wait()
if done != expected or not finished or code or problems:
    print(f'INVALID: {len(done)} of {len(expected)} cases, exit code {code}, finished {finished}, {" ".join(problems)}')
    sys.exit(3)
print(f'{len(done)} of {len(expected)} cases measured')
