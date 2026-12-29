#!/usr/bin/env python3
"""popup-place.py COMMAND... where the windows of popup-place.exe are on the screen

DISPLAY is the X server that the compositor runs in, WAYLAND_DISPLAY the compositor.
AI-assisted (Claude), original code; LGPL-2.1-or-later.
"""
import subprocess,sys,os,io
from PIL import Image
p=subprocess.Popen(sys.argv[1:],stdout=subprocess.PIPE,text=True,env={n:v for n,v in os.environ.items() if n!='DISPLAY'})
def box(im,f):
    px=im.load();xs=[];ys=[]
    for y in range(0,im.height):
        for x in range(0,im.width):
            if f(px[x,y]): xs.append(x);ys.append(y)
    return (min(xs),min(ys),max(xs)+1,max(ys)+1) if xs else None
for l in p.stdout:
    k=l.strip();im=Image.open(io.BytesIO(subprocess.run(['import','-window','root','png:-'],capture_output=True).stdout)).convert('RGB')
    print(k,'popup',box(im,lambda c:c[1]>200 and c[0]<60 and c[2]<60),'anchor',box(im,lambda c:c[0]>200 and c[1]<60 and c[2]<60),flush=True)
