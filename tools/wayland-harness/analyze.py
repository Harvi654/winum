# analyze.py PNG X Y W H SCALE : check a window box (logical coords) in a screenshot.
# Content is pure green (client) or pure blue (GL child). Reports how many
# physical pixel rows/cols at each edge are not content, and the GL child state.
import sys, math
from PIL import Image
png, x, y, w, h, s = sys.argv[1], *map(float, sys.argv[2:7])
im = Image.open(png).convert("RGB"); px = im.load()
x0, y0 = math.ceil(x * s), math.ceil(y * s)
x1, y1 = math.floor((x + w) * s) - 1, math.floor((y + h) * s) - 1
def content(p): return (p[1] > 200 and p[0] < 60 and p[2] < 60) or (p[2] > 200 and p[0] < 60 and p[1] < 60)
def line_ok(pts): return sum(content(px[a, b]) for a, b in pts) > 0.5 * len(pts)
def edge(name):
    n = 0
    for i in range(40):
        if name == "left": pts = [(x0 + i, yy) for yy in range(y0 + 40, y1 - 40, 7)]
        if name == "right": pts = [(x1 - i, yy) for yy in range(y0 + 40, y1 - 40, 7)]
        if name == "top": pts = [(xx, y0 + i) for xx in range(x0 + 40, x1 - 40, 7)]
        if name == "bottom": pts = [(xx, y1 - i) for xx in range(x0 + 40, x1 - 40, 7)]
        if line_ok(pts): return n
        n += 1
    return n
blue = black = total = 0
cx0, cx1 = x0 + (x1 - x0) * 3 // 8, x0 + (x1 - x0) * 5 // 8
cy0, cy1 = y0 + (y1 - y0) * 6 // 10, y0 + (y1 - y0) * 8 // 10
for xx in range(cx0, cx1, 5):
    for yy in range(cy0, cy1, 5):
        p = px[xx, yy]; total += 1
        blue += p[2] > 200 and p[0] < 60 and p[1] < 60
        black += max(p) < 40
res = {e: edge(e) for e in ("left", "top", "right", "bottom")}
res["gl_blue"] = round(blue / total, 2); res["gl_black"] = round(black / total, 2)
res["ok"] = all(res[e] == 0 for e in ("left", "top", "right", "bottom")) and res["gl_blue"] > 0.9
print(" ".join(f"{k}={v}" for k, v in res.items()))
