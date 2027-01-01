#!/usr/bin/env python3
"""max-place.py LOG COMMAND...   COMMAND runs max-place.exe

What a maximized window asks for, what the compositor says, where the window is seen, and where the mouse is for the program.
DISPLAY is the X server that the compositor runs in, WAYLAND_DISPLAY the compositor. LOG gets the protocol. Needs xdotool and import.
Exit code 1 if the client area isn't seen where the program believes it is, or a point of the mouse is beside, 3 if INVALID.
AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""
import os, re, subprocess, sys, threading, time

def x(*a): return subprocess.run(['xdotool', *map(str, a)], check=True, capture_output=True, text=True).stdout

def red_box():
    """the client area on the screen, from a picture of it"""
    size = subprocess.run(['import', '-window', 'root', '-depth', '8', 'ppm:-'], capture_output=True, check=True).stdout
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', size); w, h = int(m[1]), int(m[2]); data = size[m.end():]
    line = b'\xff\0\0'
    rows = [y for y in range(h) if data[y * w * 3:(y + 1) * w * 3].count(line) > 50]
    if not rows: return None
    row = data[rows[len(rows) // 2] * w * 3:(rows[len(rows) // 2] + 1) * w * 3]
    columns = [i for i in range(w) if row[i * 3:i * 3 + 3] == line]
    return columns[0], rows[0], columns[-1] + 1, rows[-1] + 1

env = dict(os.environ, WAYLAND_DEBUG='1'); env.pop('DISPLAY', None)
log = open(sys.argv[1], 'w')
p = subprocess.Popen(sys.argv[2:], stdout=subprocess.PIPE, stderr=log, text=True, env=env)
lines, ready = [], threading.Event()
def read():
    for l in p.stdout:
        lines.append(l.strip())
        if l.startswith(('READY', 'END')): ready.set()
threading.Thread(target=read, daemon=True).start()
if not ready.wait(40) or 'READY' not in lines: print('INVALID the program did not start', lines); sys.exit(3)
program = next(l for l in lines if l.startswith('PROGRAM')); print(program)
m = re.search(r'client at (-?\d+),(-?\d+) size (\d+)x(\d+)', program); cx, cy, cw, ch = map(int, m.groups())
bad = 0
box = red_box()
if not box: print('INVALID the window is not seen'); p.kill(); sys.exit(3)
print(f'SEEN client {box[0]},{box[1]} to {box[2]},{box[3]}, beside by {box[0] - cx},{box[1] - cy} and {box[2] - cx - cw},{box[3] - cy - ch}')
bad += box != (cx, cy, cx + cw, cy + ch)
# inside of what is seen, whatever the size of the screen
w, h = box[2] - box[0], box[3] - box[1]
for point in ((box[0] + w * i // 16, box[1] + h * j // 16) for i, j in ((5, 6), (8, 8), (1, 14), (15, 3))):
    x('mousemove', point[0] - 7, point[1] - 5); time.sleep(.15); count = len(lines); x('mousemove', *point); time.sleep(.35)
    got = [l for l in lines[count:] if l.startswith('MOUSE')]
    if not got: print(f'MOUSE at {point[0]},{point[1]}: nothing'); bad += 1; continue
    a, b = map(int, got[-1].split()[-1].split(','))
    print(f'MOUSE at {point[0]},{point[1]}: program {a},{b}, beside by {a - point[0]},{b - point[1]}'); bad += (a, b) != point
p.wait(); log.close()
# the protocol, without the times
text = [re.sub(r'^\[[^\]]*\]\s*', '', l.strip()) for l in open(sys.argv[1], errors='replace') if l.startswith('[')]
top = None; keep = []
for l in text:
    m = re.search(r'xdg_surface@(\d+).get_toplevel', l)
    if m: top = m[1]
    if re.search(r'xdg_toplevel@\d+\.(configure|set_maximized|unset_maximized|set_fullscreen|unset_fullscreen)|set_window_geometry|configure_bounds|confine_pointer|lock_pointer|wp_viewport@\d+\.set_(source|destination)|wl_subsurface@\d+\.set_position|(get_toplevel|get_subsurface)\(', l):
        l = re.sub(r'^\s*(\{[^}]*\}\s*)?->\s*', 'asks  ', l) if '->' in l else 'told  ' + re.sub(r'^\{[^}]*\}\s*', '', l)
        if not keep or keep[-1] != l: keep.append(l)
for l in keep: print('   ', l[:150])
print('RESULT', 'right' if not bad else f'{bad} beside'); sys.exit(1 if bad else 0)
