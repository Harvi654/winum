# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from runpy import run_path

summarize = run_path(str(Path(__file__).with_name('dim-text.py')))['summarize']


def row(t, text):
    return f'{t/1000:.3f}:ac:10:trace:{text}'


def call(t, n, name, duration):
    action = 'dispatched' if n == '0200' else 'sent from self'
    label = f'(0xdead) private [{n}] {name}'
    return [row(t, f'message:spy_enter_message {label} {action} wp=0'),
            row(t+duration, f'message:spy_exit_message {label} returned 1')]


mark = 'key:keyboard_handle_key hwnd=0xdead key=42 scan=0x2a state=0x1'
rows = [call(0,'0001','WM_CREATE',1)[0],
        row(1,'message:SPY_DumpStructure L"private" L"Edit" ex=00000000 style=40000004 0,0 1x1 parent=0xbeef menu=0'),
        call(1,'0005','WM_SIZE',0)[0], row(1,'message:SPY_DumpStructure cx=0 cy=19'),
        row(2,mark), *call(3,'0200','WM_MOUSEMOVE',0), *call(4,'000c','WM_SETTEXT',42),
        *call(47,'00c4','EM_GETLINE',0), *call(48,'00c4','EM_GETLINE',0), row(50,mark),
        row(60,mark), *call(65,'0200','WM_MOUSEMOVE',1), row(70,mark)]
out = StringIO()
with redirect_stdout(out):
    assert summarize(rows)
    assert not summarize(rows[:-1])
s = out.getvalue()
assert 'T1 kind=edit parent=? multiline=1' in s and 'calls=1 self=1 sum_ms=42' in s
assert 'ge16=1 getline=2 followed_by_getline=1' in s and 'pair=2 targets=0' in s
assert 'dead' not in s and 'private' not in s and 'beef' not in s
assert 'created=1x1 last_client=0x19 auto_hscroll=0' in s
