#!/usr/bin/env python3
"""clear-fullscreen.py COMMAND...   looks at the X server of DISPLAY, in which the compositor runs

Runs clear-fullscreen.exe, takes a picture of the screen at each LOOK, and clicks with xdotool at each CLICK. Right is green below the clear
part and red in the middle. An opaque window hides the green one. AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import subprocess
import sys


def pixel(x, y):
    out = subprocess.run(['import', '-window', 'root', '-crop', f'1x1+{x}+{y}', '-depth', '8', 'rgb:-'], capture_output=True, check=True).stdout
    return tuple(out[:3])


def name(color):
    red, green, blue = color
    if green > 150 and red < 80:
        return 'green'
    if red > 150 and green < 80:
        return 'red'
    if max(color) < 20:
        return 'black'
    return 'other%d,%d,%d' % color


wrong = count = 0
program = subprocess.Popen(sys.argv[1:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
for line in program.stdout:
    words = line.split()
    if not words or words[0] not in ('LOOK', 'CLICK'):
        print(line.rstrip(), flush=True)
        continue
    below, above = [tuple(map(int, word.split(','))) for word in words[2:4]]
    if words[0] == 'CLICK':
        # not where we look, the pointer stays there
        subprocess.run(['xdotool', 'mousemove', str(below[0] + 100), str(below[1] + 100), 'click', '1'], check=True)
    else:
        wanted = 'red' if words[1].startswith('opaque') else 'green'
        got = name(pixel(*below)), name(pixel(*above))
        good = got == (wanted, 'red')
        count += 1
        wrong += not good
        print('PASS' if good else 'FAIL', words[1], 'below the clear part', got[0] + ', wanted', wanted + ', in the middle', got[1], flush=True)
    program.stdin.write('\n')
    program.stdin.flush()
program.wait()
print(f'looks={count} wrong={wrong} exit={program.returncode}')
sys.exit(1 if wrong or not count else 0)
