"""Moves and presses the mouse for release-lost.exe, in the X server that the compositor runs in. Needs xdotool.

   DISPLAY=:N WAYLAND_DISPLAY=... release-lost.py LOG COMMAND...

LOG gets what the program writes to stderr, with WAYLAND_DEBUG=1. Ends with 0 if every case was measured and is right, 1 if one is wrong, and 2
if the measurement isn't complete. AI-assisted (Claude), original code; LGPL-2.1-or-later."""
import os, re, subprocess, sys, time

env = {k: v for k, v in os.environ.items() if k != 'DISPLAY'}
env['WAYLAND_DEBUG'] = '1'
log = open(sys.argv[1], 'w')
p = subprocess.Popen(sys.argv[2:], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log, text=True, env=env)
place, start, expected, problems, ended = 0, 0, None, [], False
counts = {'PASS': 0, 'FAIL': 0, 'INVALID': 0}


def do(*command):
    if subprocess.run(['xdotool', *command]).returncode:
        problems.append('xdotool ' + ' '.join(command))


def mark(text):
    log.flush()
    log.write(f'### {text}\n')
    log.flush()


for line in p.stdout:
    words = line.split()
    if not words:
        continue
    if words[0] == 'MOVE':
        place = (place + 1) % 5
        do('mousemove', str(620 + 9 * place), str(400 + 5 * place))
    elif words[0] in ('PRESS', 'RELEASE'):
        mark(line.strip())
        do('mousedown' if words[0] == 'PRESS' else 'mouseup', words[1])
    elif words[0] == 'CLICK':
        mark(line.strip())
        do('mousedown', words[1], 'sleep', '0.02', 'mouseup', words[1])
    else:
        print(line.strip(), flush=True)
        if words[0] == 'CASES':
            expected = int(words[1])
        elif words[0] == 'END':
            ended = True
        elif words[0] == 'CASE':
            counts[words[2]] += 1
            log.flush()
            text = open(log.name, errors='replace').read()
            events = re.findall(r'wl_pointer[@#]\d+\.(enter|leave|button)\(([^)]*)\)|(### \w+)', text[start:])
            print('    ' + ', '.join(m[2][4:] if m[2] else m[0] + ' ' + m[1].split(',')[0] + (' (gone)' if 'nil' in m[1] else '') + ({'0': ' released', '1': ' pressed'}[m[1].split(', ')[-1]] if m[0] == 'button' else '')
                                     for m in events), flush=True)
            start = len(text)
        continue
    time.sleep(.05)
    p.stdin.write('\n')
    p.stdin.flush()
p.wait()
observed = sum(counts.values())
complete = ended and observed == expected and not problems and not counts['INVALID']
print(f"expected={expected} observed={observed} passed={counts['PASS']} failed={counts['FAIL']} invalid={counts['INVALID']} ended={ended} problems={problems}")
print('COMPLETE' if complete else 'NOT COMPLETE')
sys.exit(2 if not complete else 1 if counts['FAIL'] else 0)
