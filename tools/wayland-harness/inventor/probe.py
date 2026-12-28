#!/usr/bin/env python3
"""probe.py home PNG          exit 0 if Inventor's Home page is drawn
   probe.py step PNG NAME     print one line of steps.sh"""
import sys
from common import *

mode, png = sys.argv[1], sys.argv[2]
c = inventor()
img = shot(png)
if mode == 'home':
    (x, y), (w, h) = c['at'], c['size']
    p = img.getpixel(phys((x + w * 0.6, y + h * 0.6))[:2])
    sys.exit(0 if all(abs(a - b) < 10 for a, b in zip(p, HOME)) else 1)
px = pixels(img.crop(page_box(c)))
n = len(px)
white = sum(1 for p in px if min(p) > 230) / n
black = sum(1 for p in px if max(p) < 15) / n
home = sum(1 for p in px if abs(p[0] - HOME[0]) < 12 and abs(p[2] - HOME[2]) < 16) / n
others = ' '.join(f"{o['class'].split('.')[-1]}={o['size'][0]}x{o['size'][1]}" for o in clients() if o is not c and 'Inventor' not in o['title'])
w, h = c['size']
print(f"{sys.argv[3]:8} {w}x{h} fs={c['fullscreen']} white={white:.2f} black={black:.2f} home={home:.2f} {others}")
