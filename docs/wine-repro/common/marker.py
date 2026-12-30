"""Finds a test window in a picture of the screen. AI-assisted (Claude), LGPL-2.1-or-later.

The program paints a yellow square of 16x16, RGB(250, 250, 0), at 0,0 of its client area. origin() gives that point, or None if there isn't
exactly one such square. So a picture is judged at the place where it should be, and not only by the number of its points."""
import io
import subprocess

import numpy
from PIL import Image

YELLOW = (250, 250, 0)


def screen():
    shot = subprocess.run(["import", "-window", "root", "png:-"], stdout=subprocess.PIPE, check=True).stdout
    return numpy.asarray(Image.open(io.BytesIO(shot)).convert("RGB")).astype(int)


def match(pixels, color, off=12):
    return abs(pixels - numpy.array(color)).max(axis=2) < off


def origin(pixels, size=16):
    ys, xs = numpy.nonzero(match(pixels, YELLOW))
    if not len(xs): return None
    x, y, right, bottom = xs.min(), ys.min(), xs.max() + 1, ys.max() + 1
    # the cursor may cover a few points of it, but nothing yellow may be somewhere else
    if right - x != size or bottom - y != size or len(xs) < size * size // 2: return None
    return int(x), int(y)


def share(pixels, box, color):
    """How much of the box x, y, width, height has the color, 0 to 1. A part outside of the screen counts as wrong."""
    x, y, width, height = box
    if x < 0 or y < 0: return 0.0
    return float(match(pixels[y:y + height, x:x + width], color).sum()) / (width * height)
