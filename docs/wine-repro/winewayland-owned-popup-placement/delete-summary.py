"""Count dedicated Delete trace records without exposing user input."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter
from pathlib import Path
import re
import sys
from panel import prefix

hardware = re.compile(r' key=111 scan=0x153 state=(0x1|0)\b')
translation = re.compile(r'Translating key .* \(002e\), scancode ([0-9a-f]+)')
queue = re.compile(r'got type \d+ msg (10[012456]) .* hwnd \w+ wp ([0-9a-f]+) lp ([0-9a-f]+)')
spy = re.compile(r'.*\[0(10[012456])\] WM_\w+ (?:sent|dispatched).* wp=([0-9a-f]+) lp=([0-9a-f]+)')
fields = ('physical_down','physical_up','queue_down','queue_up','translate',
          'queue_del_char','proc_down','proc_up','proc_del_char')


def summarize(rows):
    counts = Counter()
    for line in rows:
        if not (p := prefix.match(line)):
            continue
        _, _, ch, fn, s = p.groups()
        if ch == 'key' and fn == 'keyboard_handle_key' and (m := hardware.search(s)):
            counts['physical_down' if int(m[1],0) else 'physical_up'] += 1
        elif ch == 'key' and fn == 'NtUserTranslateMessage' and (m := translation.match(s)):
            counts['translate'] += (int(m[1],16) & 0x1ff) == 0x153
        else:
            if ch == 'msg':
                stage, m = 'queue', queue.match(s)
            elif ch == 'message' and fn == 'spy_enter_message':
                stage, m = 'proc', spy.match(s)
            else:
                continue
            if not m or (int(m[3],16) >> 16) & 0x1ff != 0x153:
                continue
            kind = int(m[1],16) & 3
            if int(m[2],16) == (0x7f if kind == 2 else 0x2e):
                counts[stage + ('_down','_up','_del_char')[kind]] += 1
    return ' '.join(f'{key}={counts[key]}' for key in fields)


if __name__ == '__main__':
    path, = Path(sys.argv[1]).glob('autocad-*.log')
    with path.open(errors='replace') as lines:
        print(summarize(lines))
