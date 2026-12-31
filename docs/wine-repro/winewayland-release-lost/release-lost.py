"""Moves and presses the mouse for release-lost.exe, in the X server that the compositor runs in. Needs xdotool.

   DISPLAY=:N WAYLAND_DISPLAY=... release-lost.py LOG COMMAND...

LOG gets what the program writes to stderr, with WAYLAND_DEBUG=1. AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import os, re, subprocess, sys, time

env = {k: v for k, v in os.environ.items() if k != 'DISPLAY'}
env['WAYLAND_DEBUG'] = '1'
log = open(sys.argv[1], 'w')
p = subprocess.Popen(sys.argv[2:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log, text=True, env=env)
place, start = 0, 0


def do(*command):
    subprocess.run(['xdotool', *command])


for line in p.stdout:
    words = line.split()
    if not words:
        continue
    if words[0] == 'MOVE':
        place = (place + 1) % 5
        do('mousemove', str(620 + 9 * place), str(400 + 5 * place))
    elif words[0] in ('PRESS', 'RELEASE'):
        log.flush()
        log.write(f'### {line.strip()}\n')
        log.flush()
        do('mousedown' if words[0] == 'PRESS' else 'mouseup', *(words[1:] or ['1']))
    else:
        print(line.strip(), flush=True)
        if words[0] == 'CASE':
            log.flush()
            text = open(log.name, errors='replace').read()
            events = re.findall(r'wl_pointer[@#]\d+\.(enter|leave|button)\(([^)]*)\)|(### \w+)', text[start:])
            print('    ' + ', '.join(m[2][4:] if m[2] else m[0] + ({'0': ' released', '1': ' pressed'}[m[1].split(', ')[-1]] if m[0] == 'button' else '') for m in events), flush=True)
            start = len(text)
        continue
    time.sleep(.05)
    p.stdin.write('\n')
    p.stdin.flush()
