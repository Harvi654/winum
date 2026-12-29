#!/usr/bin/env python3
"""wpf-edge.py FILE COMMAND...    runs wpfedge.exe, moves the mouse to the places it writes to FILE, and looks at the screen

COMMAND: wine wpfedge.exe Z:FILE [grow|full] [software]. DISPLAY is the X server that the compositor runs in.
AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""
import subprocess,sys,os,io,time
from PIL import Image
f=sys.argv[1]; cmd=sys.argv[2:]
p=subprocess.Popen(cmd,env={n:v for n,v in os.environ.items() if n!='DISPLAY'})
mv=lambda x,y: subprocess.run(['xdotool','mousemove',str(x),str(y)])
def rows():
    im=Image.open(io.BytesIO(subprocess.run(['import','-window','root','png:-'],capture_output=True).stdout)).convert('RGB')
    im.save(f+'.png')
    g=[y-100 for y in range(100,720) if (lambda c:c[1]>150 and c[0]<120)(im.getpixel((402,y)))]
    return f'green {g[0]}..{g[-1]+1} ({len(g)})' if g else 'none'
pos=0;t=time.time()
while time.time()-t<45:
    try: s=open(f).read()
    except OSError: s=''
    for l in s[pos:].splitlines():
        w=l.split()
        if w[:1]==['AT']:
            mv(900,500);time.sleep(.05);mv(int(w[1])-1,w[2]);mv(w[1],w[2]);time.sleep(.35);print('at',int(w[2])-100,rows(),flush=True)
        else: print(l,flush=True)
    pos=len(s)
    if 'END' in s or p.poll() is not None: break
    time.sleep(.03)
