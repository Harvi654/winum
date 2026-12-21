"""Synthetic trace with signed coordinates, child routing and a long close."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy

summarize = runpy.run_path(str(Path(__file__).with_name('frame-events.py')))['summarize']
rows = [
    'waylanddrv:WAYLAND_WindowPosChanged hwnd 0xabc new_rects { window (-964,-4)-(-4,1036)',
    'waylanddrv:wayland_surface_update_state_toplevel hwnd=0xabc window_state=0 current->state=0',
    'message:spy_enter_message (0xdef) "PRIVATE" [0084] WM_NCHITTEST sent from self wp=00000000 lp=0100fffb',
    'message:spy_exit_message (0xdef) "PRIVATE" [0084] WM_NCHITTEST returned 00000001',
    'message:spy_enter_message (0xabc) "PRIVATE" [0084] WM_NCHITTEST sent from self wp=00000000 lp=0100fffa',
    'message:spy_exit_message (0xabc) "PRIVATE" [0084] WM_NCHITTEST returned 0000000b',
    'message:spy_enter_message (0xabc) "PRIVATE" [0020] WM_SETCURSOR sent from self wp=00000abc lp=0201000b',
    'message:spy_enter_message (0xabc) "PRIVATE" [00a1] WM_NCLBUTTONDOWN dispatched wp=0000000b lp=0100fffa',
    'key:keyboard_handle_key hwnd=0xabc key=42 scan=0x2a state=0x1',
    'message:spy_enter_message (0xabc) "PRIVATE" [0010] WM_CLOSE sent from self wp=00000000 lp=00000000',
    'message:spy_exit_message (0xabc) "PRIVATE" [0010] WM_CLOSE returned 00000000',
    'waylanddrv:WAYLAND_DestroyWindow 0xabc',
]
out = StringIO()
with redirect_stdout(out):
    summarize(f'{n}.000:0001:0002:trace:{row}' for n,row in enumerate(rows))
s = out.getvalue()
assert 'hits=2 right=2 right_root/child_or_other=1/1 right_client/edge=1/1' in s
assert 'edge_cursor_click=1 nc_down=1' in s
assert 'close_return_ms=1000 destroy_ms=2000 thread_gaps_500ms=2' in s
assert 'enter_0010->exit_0010' in s
assert 'PRIVATE' not in s and '0xabc' not in s

creation = [
    'message:spy_enter_message (0xdef) "PRIVATE" [0081] WM_NCCREATE sent from self wp=0 lp=0',
    'message:SPY_DumpStructure "PRIVATE" "PRIVATE" ex=00000000 style=50000000 0,0 100x100 parent=0xabc menu=(nil) inst=(nil) params=(nil)',
]
trace = [f'{n}.000:0001:0002:trace:{row}' for n,row in enumerate(creation + rows)]
trace[-2:-2] = ['11.500:0001:0003:trace:win:calc_ncsize PRIVATE']
out = StringIO()
with redirect_stdout(out):
    summarize(trace, detail=True)
s = out.getvalue()
assert 'inside_1_2/3_4/5_8=2/0/0' in s and 'role=child_depth_1 hits=1' in s
assert 'open_messages=0010 other_events=1' in s and 'calc_ncsize' in s
assert 'PRIVATE' not in s and '0xdef' not in s and '0xabc' not in s

border_rows = rows[:2] + [
    'waylanddrv:WAYLAND_WindowPosChanged hwnd 0xdef new_rects { window (-4,-4)-(4,1036)',
    'waylanddrv:wayland_win_data_update_wayland_state hwnd=0xdef subsurface owner=0xabc',
    'key:keyboard_handle_key hwnd=0xabc key=42 scan=0x2a state=0x1',
    'waylanddrv:WAYLAND_DestroyWindow 0xdef',
    'key:keyboard_handle_key hwnd=0xabc key=42 scan=0x2a state=0x1',
]
out = StringIO()
with redirect_stdout(out):
    summarize((f'{n}.000:0001:0002:trace:{row}' for n,row in enumerate(border_rows)), borders=True)
s = out.getvalue()
assert 'strips=1 R[0,8)/sub' in s and 'mark=2 max=0 strips=0' in s, s
assert '0xdef' not in s

# The metrics check has no Shift checkpoints. Ignore nested dialog closes.
unmarked = rows[:2] + [
    'message:spy_enter_message (0xdef) "PRIVATE" [0010] WM_CLOSE sent from self wp=0 lp=0',
] + rows[9:]
out = StringIO()
with redirect_stdout(out):
    summarize((f'{n}.000:0001:0002:trace:{row}' for n,row in enumerate(unmarked)), detail=True)
assert 'close_return_ms=1000 destroy_ms=2000' in out.getvalue(), out.getvalue()
