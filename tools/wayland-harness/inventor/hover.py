#!/usr/bin/env python3
"""hover.py OUT_PREFIX - move the pointer off and then onto the first
recent-file row of Inventor's Home page and print how long until the row
changes (hover_on) and until it is back as it was after the pointer left
(hover_off); "none" if it did not happen within WAIT seconds.
TARGET=fx,fy,fw  row centre and width as fractions of the window."""
import os, sys, time
from common import *

VPTR = os.path.join(os.environ['WLT_STATE'], 'vptr', 'in')
WAIT = float(os.environ.get('WAIT', '5'))


def move(x, y):
    with open(VPTR, 'w') as f:
        f.write('move %d %d\n' % (x, y))


def until(cond, path):
    t = time.time()
    while time.time() - t < WAIT:
        if cond(pixels(shot(path).crop(box))):
            return time.time() - t
    return None


out = sys.argv[1]
c = inventor()
(x0, y0), (w, h) = c['at'], c['size']
fx, fy, fw = (float(v) for v in os.environ.get('TARGET', '0.20,0.203,0.45').split(','))
rx, ry = x0 + int(w * fx), y0 + int(h * fy)
box = phys((rx - w * fw / 2, ry - 8, rx + w * fw / 2, ry + 8))
away = (x0 + w // 2, y0 + int(h * 0.6))
move(*away)
time.sleep(1.5)
base = shot(out + '-0.png')
row = pixels(base.crop(box))
px = pixels(base.crop(page_box(c)))
white = sum(1 for p in px if min(p) > 240) / len(px)
move(rx, ry)
on = until(lambda p: p != row, out + '-1.png')
off = None
if on is not None:
    move(*away)
    off = until(lambda p: p == row, out + '-2.png')
fmt = lambda v: '%.2fs' % v if v is not None else 'none'
print(f'white={white:.2f} hover_on={fmt(on)} hover_off={fmt(off)}')
