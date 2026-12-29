#!/usr/bin/env python3
"""splitter.py COMMAND... drags the borders of splitter.exe

DISPLAY is the X server that the compositor runs in, WAYLAND_DISPLAY the compositor. The exit code is 1 if a border is wrong,
3 and INVALID if not each of the seven was dragged.
AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""
import subprocess,sys,os,time
p=subprocess.Popen(sys.argv[1:],stdout=subprocess.PIPE,text=True,env={n:v for n,v in os.environ.items() if n!='DISPLAY'})
def x(*a): subprocess.run(['xdotool',*map(str,a)],check=True)
seen,invalid,finished=[],False,False
for l in p.stdout:
    if l.startswith('mode '): seen.append(int(l.split()[1].rstrip(':')))
    if l.startswith('INVALID'): invalid=True
    if l.startswith('DONE'): finished=True;continue
    if not l.startswith('GO'): print(l.strip(),flush=True);continue
    _,m,a,b=l.split();a=int(a)+(0 if m!='3' else 1);b=int(b)
    x('mousemove',a-60,b);time.sleep(.1)
    for d in range(-40,1,8): x('mousemove',a+d,b);time.sleep(.02)
    time.sleep(.2);x('mousedown',1);time.sleep(.15)
    for d in range(5,151,5): x('mousemove',a+d,b);time.sleep(.015)
    time.sleep(.15);x('mouseup',1)
code=p.wait()
if seen!=list(range(7)) or invalid or not finished or code not in (0,1): print('INVALID: modes',seen,'exit code',code);sys.exit(3)
print('7 of 7 dragged,','all right' if not code else 'NOT all right');sys.exit(code)
