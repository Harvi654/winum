"""Report only Delete routing, anonymous focus changes and accelerator events."""
# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from collections import Counter
from pathlib import Path
import re
import sys
from panel import prefix

queue = re.compile(r'got type 7 msg ([0-9a-f]+) .* hwnd (\w+) wp ([0-9a-f]+) lp ([0-9a-f]+)')
spy = re.compile(r'\s*\((0x[0-9a-f]+)\) .*\[(0007|0008|010[0145]|0111)\] WM_\w+ (sent|dispatched).* wp=([0-9a-f]+)')
accel = re.compile(r'.*msg->message 010[04], wParam 0*2e,')
keys = {0x100:'down',0x101:'up',0x104:'sysdown',0x105:'sysup'}


def summarize(rows):
    ids, focus, clicks, start, previous = {}, {}, {}, {}, {}
    counts = Counter()
    def name(pid, hwnd):
        if not hwnd:
            return '?'
        return 'W%d' % ids.setdefault((pid,hwnd),len(ids)+1)

    for line in rows:
        if not (p := prefix.match(line)):
            continue
        pid,tid,ch,fn,s = p.groups()
        thread = pid,tid
        if ch == 'msg' and (q := queue.match(s)):
            code = int(q[1],16)
            if code == 0x201:
                clicks[pid] = q[2]
            if code not in keys or int(q[3],16) != 0x2e:
                continue
            tick = round(float(line.split(':',1)[0])*1000)
            if code in (0x100,0x104):
                start[pid] = tick
            counts['queue'] += 1
            if counts['queue'] <= 12:
                lp = int(q[4],16)
                print(f'queue={keys[code]} target={name(pid,q[2])} focus={name(pid,focus.get(thread))} '
                      f'click={name(pid,clicks.get(pid))} scan={(lp>>16)&255:#x} extended={(lp>>24)&1}')
            continue
        if ch == 'message' and fn == 'spy_enter_message' and (m := spy.match(s)):
            code = int(m[2],16)
            if code == 7:
                focus[thread] = m[1]
            elif code == 8 and focus.get(thread) == m[1]:
                del focus[thread]
            if pid not in start or not 0 <= round(float(line.split(':',1)[0])*1000)-start[pid] <= 750:
                continue
            if code in keys and int(m[4],16) == 0x2e:
                event = m[3] + '_' + keys[code]
            elif code in (7,8,0x111):
                event = {7:'focus_in',8:'focus_out',0x111:'command'}[code]
            else:
                continue
            counts[event] += 1
            if counts[event] <= 8:
                print(f'event={event} window={name(pid,m[1])}')
        elif ch == 'accel' and pid in start and 0 <= round(float(line.split(':',1)[0])*1000)-start[pid] <= 750:
            if fn == 'NtUserTranslateAccelerator':
                previous[thread] = bool(accel.match(s))
                counts['lookup'] += int(previous[thread])
            elif previous.get(thread):
                if 'found accel for virt_key 002e' in s:
                    counts['match'] += 1
                if 'incorrect SHIFT/CTRL/ALT' in s:
                    counts['modifier_mismatch'] += 1
                if 'sending WM_' in s:
                    counts['accelerator_send'] += 1
                if "won't send" in s:
                    counts['blocked'] += 1
    print(' '.join(f'{key}={counts[key]}' for key in
                   ('queue','lookup','match','modifier_mismatch','accelerator_send','blocked','command')))


if __name__ == '__main__':
    path, = Path(sys.argv[1]).glob('autocad-*.log')
    with path.open(errors='replace') as lines:
        summarize(lines)
