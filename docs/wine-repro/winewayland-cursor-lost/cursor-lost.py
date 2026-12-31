"""Moves the mouse for cursor-lost.exe and reads from WAYLAND_DEBUG whether the compositor was given a picture for the pointer.

   DISPLAY=:N WAYLAND_DISPLAY=... cursor-lost.py LOG COMMAND...      a compositor that runs in the X server :N. Needs xdotool.

AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import os, re, subprocess, sys, time

env={k:v for k,v in os.environ.items() if k!='DISPLAY'}; env['WAYLAND_DEBUG']='1'
log=open(sys.argv[1],'w')
p=subprocess.Popen(sys.argv[2:],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,text=True,env=env)
n=0
def state():
    log.flush(); s=open(log.name,errors='replace').read()
    last=None
    for m in re.finditer(r'wl_pointer[@#]\d+\.(enter|leave|set_cursor)\(([^)]*)\)|cursor_shape_device_v1[@#]\d+\.(set_shape)\(([^)]*)\)',s):
        if m[1]=='enter': last='enter, nothing set'
        elif m[1]=='leave': last='left'
        elif m[1]=='set_cursor': last='HIDDEN' if 'nil' in m[2] else 'visible, hot spot '+','.join(m[2].split(', ')[2:])
        else: last='visible (shape)'
    return last
for line in p.stdout:
    if line.startswith('INFO'): print('    '+line.strip()[5:],flush=True)
    if not line.startswith('CASE'): continue
    n+=1; a=state()
    for i in range(4):
        subprocess.run(['xdotool','mousemove',str(600+7*i+n),str(400+5*i)]); time.sleep(.12)
    b=state(); print(f'{line.strip()[5:]:62} before a move: {a:27} after: {b}',flush=True)
    p.stdin.write('\n'); p.stdin.flush()
