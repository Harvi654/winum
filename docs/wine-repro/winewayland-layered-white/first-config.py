"""How each toplevel starts, from WAYLAND_DEBUG=1: python3 first.py FILE"""
import re,sys,collections
top={};sx={};out=[]
for l in open(sys.argv[1],errors='replace'):
    m=re.search(r'xdg_surface@(\d+)\.get_toplevel\(new id xdg_toplevel@(\d+)',l)
    if m:
        w={'ask':None,'commit':False,'state':None,'acked':None,'first':None,'last':None}; top[m[2]]=w; sx[m[1]]=w; out.append(w); continue
    m=re.search(r'-> xdg_toplevel@(\d+)\.set_(fullscreen|maximized)\(',l)
    if m and m[1] in top:
        w=top[m[1]]; w['ask']=w['ask'] or m[2]; continue
    m=re.search(r' xdg_toplevel@(\d+)\.configure\((\d+), (\d+)',l)
    if m and '->' not in l and m[1] in top: top[m[1]]['state']=(int(m[2]),int(m[3])); continue
    m=re.search(r' xdg_surface@(\d+)\.configure\((\d+)\)',l)
    if m and '->' not in l and m[1] in sx: w=sx[m[1]]; w.setdefault('c',{})[m[2]]=w['state']; continue
    m=re.search(r'-> xdg_surface@(\d+)\.ack_configure\((\d+)\)',l)
    if m and m[1] in sx:
        w=sx[m[1]]; s=w.get('c',{}).get(m[2]); w['first']=w['first'] or s; w['last']=s
c=collections.Counter()
for w in out: c[(w['ask'] or 'nothing asked', 'first shown '+('ordinary' if w['first']==(0,0) else 'never' if w['first'] is None else 'with its size'))]+=1
for k,v in sorted(c.items()): print(v,*k,sep=', ')
