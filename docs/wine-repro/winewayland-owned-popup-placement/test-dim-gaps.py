# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from runpy import run_path

summarize = run_path(str(Path(__file__).with_name('dim-gaps.py')))['summarize']


def row(ms, payload, thread='10'):
    return f'{ms/1000:.3f}:ac:{thread}:trace:{payload}'


def msg(ms, code, name, kind):
    action = 'exit' if kind == 'returned' else 'enter'
    return row(ms, f'message:spy_{action}_message (0xdead) private [{code}] {name} {kind} wp=0')


def move(ms):
    return [msg(ms,'0200','WM_MOUSEMOVE',k) for k in ('dispatched','returned')]


mark = 'key:keyboard_handle_key hwnd=0xdead key=42 scan=0x2a state=0x1'
pointer = 'cursor:pointer_handle_motion_internal hwnd=0xdead screen_xy=1234,56'
rows = [row(0,mark), *move(1), msg(5,'000f','WM_PAINT','sent'),
        msg(10,'0046','WM_WINDOWPOSCHANGING','sent'), row(12,pointer,'11'),
        row(43,pointer,'11'), row(90,pointer,'11'),
        msg(92,'0046','WM_WINDOWPOSCHANGING','returned'), msg(96,'000f','WM_PAINT','returned'),
        *move(101), *move(190), row(200,mark), row(250,mark), *move(270), *move(280), row(300,mark)]
out = StringIO()
with redirect_stdout(out):
    assert summarize(rows)
    assert not summarize(rows[:-1])
s = out.getvalue()
assert 'pair=1 moves=3 gaps_ge40=2 with_motion=1' in s
assert '0046=82' in s and '000f=9' in s and 'outside=9' in s
assert 'quiet_ms=82 motion=3 thread_events=4 edge=in0046->out0046' in s
assert 'pair=2 moves=2 gaps_ge40=0 with_motion=0' in s
assert 'dead' not in s and 'private' not in s and '1234' not in s
