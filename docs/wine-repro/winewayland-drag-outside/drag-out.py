#!/usr/bin/env python3
"""drag-out.py COMMAND... moves the mouse for drag-out.exe. DISPLAY is the X server that the compositor runs in, WAYLAND_DISPLAY the compositor.
AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import os,subprocess,sys
p=subprocess.Popen(sys.argv[1:],stdout=subprocess.PIPE,text=True,env={n:v for n,v in os.environ.items() if n!='DISPLAY'})
done=False
for l in p.stdout:
    if 'GO ' not in l: print(l.rstrip(),flush=True);done|=l.startswith('DONE');continue
    w=l.split()[-3:]
    subprocess.run(['xdotool']+(['mousemove',w[1],w[2]] if w[0]=='move' else ['mousedown' if w[0]=='down' else 'mouseup','1']),check=True)
code=p.wait()
if not done: print('INVALID');sys.exit(3)
sys.exit(code)
