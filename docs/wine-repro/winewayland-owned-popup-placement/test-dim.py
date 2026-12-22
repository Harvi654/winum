# AI-assisted (Codex), original code. LGPL-2.1-or-later.
from contextlib import redirect_stdout
from io import StringIO
from dim import summarize

def event(t, text):
    return f'{t:.3f}:ac:10:trace:{text}'

def mark(t):
    return event(t, 'key:keyboard_handle_key serial=2 hwnd=0xdead key=42 scan=0x2a state=0x1')

pos = 'waylanddrv:WAYLAND_WindowPosChanged hwnd 0xdead new_rects { window '
motion = 'cursor:pointer_handle_motion_internal hwnd=0xdead private'
rows = [mark(1), event(1.1,motion), event(1.12,motion), event(1.13,motion).replace(':ac:', ':ab:'),
        event(1.2,pos+'(0,0)-(120,30)'), event(1.3,pos+'(2,2)-(122,32)'),
        event(1.4,pos+'(2,2)-(122,32)'), event(1.5,'waylanddrv:attach surface=x shm_buffer=y (120x30)'),
        mark(2), event(3,motion), mark(4), mark(5)]
out = StringIO()
with redirect_stdout(out):
    assert summarize(rows)
    assert not summarize(rows[:-1])
s = out.getvalue()
assert 'motion=2 motion_per_s=2.0 motion_gap_p95/max_ms=20/20' in s
assert 'pos=3 small=3 small_changed=1' in s and 'small_shm=1' in s
assert 'pair=2 ms=1000 motion=-' in s and 'marks=3 pairs=1' in s
assert 'dead' not in s and 'private' not in s

out = StringIO()
with redirect_stdout(out):
    assert summarize(rows + [event(6, 'key:keyboard_handle_key serial=1 hwnd=0xdead key=1 scan=0x1 state=1'),
                             mark(7)], intervals=True)
s = out.getvalue()
assert 'interval=2-3 ms=2000 motion=1' in s
assert 'interval=4-5 ms=2000 motion=-' in s and 'esc=1 other_down=0' in s
assert 'marks=5 intervals=4' in s and 'shm_per_s=1.0' in s
assert 'dead' not in s and 'private' not in s
