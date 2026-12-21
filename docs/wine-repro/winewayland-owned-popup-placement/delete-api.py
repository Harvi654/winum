"""Count keyboard translation calls on the thread observing hardware Delete."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter
from pathlib import Path
import re
import sys
from panel import prefix

down = re.compile(r'got type 7 msg 10[04] .* hwnd \w+ wp 0*2e lp ([0-9a-f]+)')
mapping = re.compile(r'code (\d+), type (\d+),')
focus = re.compile(r'.*\[0007\] WM_SETFOCUS ')


def report(rows):
    starts, pending, counts = {}, {}, Counter()
    seen = False
    for line in rows:
        if not (p := prefix.match(line)):
            continue
        pid, tid, channel, fn, s = p.groups()
        thread = pid,tid
        if channel == 'keyboard':
            seen = True
        if channel == 'msg' and (m := down.match(s)) and (int(m[1],16)>>16)&0x1ff == 0x153:
            starts[thread] = float(line.split(':',1)[0])
            for api in ("NtUserMapVirtualKeyEx","NtUserToUnicodeEx"):
                pending.pop((thread,api),None)
        if thread not in starts:
            continue
        if float(line.split(':',1)[0])-starts[thread] > .75:
            del starts[thread]
            for api in ("NtUserMapVirtualKeyEx","NtUserToUnicodeEx"):
                pending.pop((thread,api),None)
            continue
        if fn == 'spy_enter_message' and focus.match(s):
            counts['focus_in'] += 1
        if channel != 'keyboard':
            continue
        k = thread,fn
        if fn == 'NtUserMapVirtualKeyEx' and (m := mapping.match(s)):
            code, kind = map(int,m.groups())
            pending.pop(k,None)
            if code == 46 and kind in (0,2,4):
                pending[k] = 'map_char' if kind == 2 else 'map_scan'
                counts[pending[k]] += 1
        elif fn == 'NtUserToUnicodeEx' and s.startswith('virt '):
            pending.pop(k,None)
            if s.startswith('virt 0x2e,'):
                pending[k] = 'unicode'
                counts['unicode'] += 1
        elif k in pending and s.startswith(('returning ', 'ret ')):
            kind = pending.pop(k)
            result = int(s.split()[1].rstrip(','),0)
            if kind in ('map_char','unicode'):
                counts[kind+('_nonzero' if result else '_zero')] += 1
    print('keyboard_trace=%d' % seen, ' '.join(f'{key}={counts[key]}' for key in
          ('map_char','map_char_zero','map_char_nonzero','map_scan','unicode',
           'unicode_zero','unicode_nonzero','focus_in')))


if __name__ == '__main__':
    path, = Path(sys.argv[1]).glob('autocad-*.log')
    with path.open(errors='replace') as rows:
        report(rows)
