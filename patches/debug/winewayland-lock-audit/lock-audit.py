"""Names the places of the AUDIT lines. AI-assisted (Claude), LGPL-2.1-or-later.

   lock-audit.py DIRECTORY LOG...      DIRECTORY has win32u.so and winewayland.so of that build, not stripped. Exit code 1 if a lock was reported"""
import sys,re,subprocess,bisect
S=sys.argv[1]+'/'
t={}
def sym(lib,off):
    if lib not in t:
        t[lib]=sorted((int(a,16),n) for a,k,n in (l.split() for l in subprocess.run(['nm','--defined-only',S+lib],capture_output=True,text=True).stdout.splitlines()) if k in 'tT')
    i=bisect.bisect_right(t[lib],(off,'~'))-1; return t[lib][i][1]
seen={}
for f in sys.argv[2:]:
    cur=None; st=[]
    for l in open(f,errors='replace'):
        if l.startswith('AUDIT'):
            cur=l.split()[1]; st=[]; key=None; continue
        m=re.match(r'\S*/(win32u|winewayland)\.so\((?:[^)+]*)\+0x([0-9a-f]+)\)\[',l)
        if cur and m:
            n=sym(m[1]+'.so',int(m[2],16)) if '(+' in l else re.search(r'\(([^+)]*)',l)[1]
            if n in('audit_lock','audit_win_data','user_lock','get_user_handle_ptr'): continue
            st.append(n)
        elif cur and '.so' not in l:
            seen.setdefault((cur,' < '.join(st)),0); cur=None
    if cur: seen.setdefault((cur,' < '.join(st)),0)
for (k,s) in sorted(seen): print(k,':',s[:230])
print(len(seen), 'places'); sys.exit(bool(seen))
