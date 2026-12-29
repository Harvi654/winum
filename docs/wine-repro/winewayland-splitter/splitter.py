#!/usr/bin/env python3
"""splitter.py COMMAND... drags the borders of splitter.exe

DISPLAY is the X server that the compositor runs in, WAYLAND_DISPLAY the compositor.
AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""
import subprocess,sys,os,time
p=subprocess.Popen(sys.argv[1:],stdout=subprocess.PIPE,text=True,env={n:v for n,v in os.environ.items() if n!='DISPLAY'})
def x(*a): subprocess.run(['xdotool',*map(str,a)],check=True)
for l in p.stdout:
    if not l.startswith('GO'): print(l.strip(),flush=True);continue
    _,m,a,b=l.split();a=int(a)+(0 if m!='3' else 1);b=int(b)
    x('mousemove',a-60,b);time.sleep(.1)
    for d in range(-40,1,8): x('mousemove',a+d,b);time.sleep(.02)
    time.sleep(.2);x('mousedown',1);time.sleep(.15)
    for d in range(5,151,5): x('mousemove',a+d,b);time.sleep(.015)
    time.sleep(.15);x('mouseup',1)
