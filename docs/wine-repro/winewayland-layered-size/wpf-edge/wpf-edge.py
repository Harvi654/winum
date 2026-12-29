#!/usr/bin/env python3
"""wpf-edge.py DIRECTORY COMMAND...    runs wpfedge.exe, moves the mouse to the places it names, and looks at the screen

COMMAND: wine wpfedge.exe FILE [grow|full] [software]. FILE is replaced by the name of a new file in DIRECTORY, in the form Z:\\..., so
that nothing of an earlier run can be read. Each picture of the screen is kept there. DISPLAY is the X server that the compositor runs in.
Exit code 3 and INVALID if the program didn't end by itself with all four places. What was seen isn't judged.
AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""
import io
import os
import subprocess
import sys
import tempfile
import time

from PIL import Image

PLACES, SECONDS = [5, 100, 300, 580], 45
if len(sys.argv) < 3 or 'FILE' not in sys.argv[2:]:
    sys.exit(__doc__)
directory = tempfile.mkdtemp(prefix='wpf-edge-', dir=sys.argv[1])
name = os.path.join(os.path.abspath(directory), 'log')
command = ['Z:' + name.replace('/', '\\') if word == 'FILE' else word for word in sys.argv[2:]]


def move(x, y):
    subprocess.run(['xdotool', 'mousemove', str(x), str(y)], check=True)


def rows(place):
    shot = subprocess.run(['import', '-window', 'root', 'png:-'], capture_output=True, check=True).stdout
    image = Image.open(io.BytesIO(shot)).convert('RGB')
    image.save(os.path.join(directory, f'{place}.png'))
    green = [y - 100 for y in range(100, 720) if (lambda c: c[1] > 150 and c[0] < 120)(image.getpixel((402, y)))]
    return f'green {green[0]}..{green[-1] + 1} ({len(green)})' if green else 'none'


print('files:', directory)
program = subprocess.Popen(command, env={n: v for n, v in os.environ.items() if n != 'DISPLAY'})
position, places, end, start = 0, [], False, time.time()
while not end and time.time() - start < SECONDS:
    ended = program.poll() is not None      # before the file is read, so that its last lines are not missed
    text = open(name).read() if os.path.exists(name) else ''
    whole = text.rfind('\n') + 1            # a line may be written in this moment
    for line in text[position:whole].splitlines():
        words = line.split()
        if words[:1] == ['AT']:
            x, y = int(words[1]), int(words[2])
            move(900, 500)
            time.sleep(.05)
            move(x - 1, y)
            move(x, y)
            time.sleep(.35)
            places.append(y - 100)
            print('at', y - 100, rows(y - 100), flush=True)
        else:
            print(line, flush=True)
            end = end or words[:1] == ['END']
    position = whole
    if ended:
        break
    time.sleep(.03)
try:
    code = program.wait(10)
except subprocess.TimeoutExpired:
    program.kill()
    code = 'none, it was stopped'
if places != PLACES or not end or code:
    print(f'INVALID: places {places}, END {end}, exit code {code}')
    sys.exit(3)
print('4 of 4 places')
