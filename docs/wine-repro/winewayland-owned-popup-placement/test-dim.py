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

# Two moving bins, a stationary bin and a partial bin. Only the first
# moving bin includes a changed rectangle and a buffer attachment.
samples = [mark(1), event(1.001, pos+'(0,0)-(120,30)')]
for i in range(4):
    for j in range(3):
        x = 4321 + (0 if i == 2 else j*3)
        samples.append(event(1.002+i*.05+j*.005, motion+f' screen_xy={x},77').replace(':10:', ':11:'))
    if i == 0:
        samples.extend([event(1.02, pos+'(2,2)-(122,32)'),
                        event(1.03, 'waylanddrv:attach surface=x shm_buffer=y (120x30)')])
out = StringIO()
with redirect_stdout(out):
    assert summarize(samples + [mark(1.18), mark(2), mark(3)], activity=True)
s = out.getvalue()
assert 'bins50=3 active=2 no_change=1 no_shm=1 neither=1' in s
assert 'W1 common_size=120x30 changes=1 active_changes=1 no_change=1 quiet_thread=1' in s
assert 'bins50=20 active=0' in s
assert '4321' not in s and 'dead' not in s and 'private' not in s

from dim import Activity
a = Activity(1000)
sub = 'wayland_surface_reconfigure_subsurface'
def record(t, name, data):
    a.record(f'{t}:', '10', name, data)

for i, (x, sx) in enumerate([(0,4), (5,9), (8,9), (8,12), (8,12)]):
    t = 1.01 + i*.05
    record(t, 'WAYLAND_WindowPosChanged', f'hwnd 0xdead new_rects {{ window ({x},0)-({120+i},30)')
    record(t, sub, f'hwnd=0xdead rect=({sx},4)-(125,34)')
record(1.27, 'WAYLAND_DestroyWindow', '0xdead')
record(1.28, sub, 'hwnd=0xdead rect=(19,4)-(125,34)')
out = StringIO()
with redirect_stdout(out):
    a.compare('0xdead', set(range(6)))
assert 'sub_calls=6 active_moves_win/sub=2/2 bins_both/win_only/sub_only=1/1/1' in out.getvalue()


def mouse(t, kind, tid='10', title='private'):
    action = 'exit' if kind == 'returned' else 'enter'
    text = f'message:spy_{action}_message   (0xdead) {title} [0200] WM_MOUSEMOVE {kind}  wp=0'
    return event(t, text).replace(':10:', f':{tid}:')


out = StringIO()
with redirect_stdout(out):
    assert summarize([mark(1), mouse(1.01, 'dispatched'), mouse(1.012, 'sent'),
                      mouse(1.015, 'returned'), mouse(1.016, 'returned', title='DefWindowProc:'),
                      mouse(1.02, 'returned', tid='11'), mouse(1.03, 'returned'),
                      mouse(1.04, 'dispatched'), mouse(1.041, 'returned'), mark(2),
                      mark(3), mouse(3.1, 'dispatched'), mark(4)], activity=True)
s = out.getvalue()
assert 'dispatched_pairs=2 sent_moves=1 unmatched=1' in s
assert 'handler_p50/p95/max_ms=1/20/20 between_p50/p95/max_ms=10/10/10 handler_ge16ms=1' in s
assert 'dispatched_pairs=0 sent_moves=0 unmatched=1' in s
assert 'dead' not in s and 'private' not in s
