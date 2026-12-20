"""Synthetic traces only. Keep the report anonymous."""
from contextlib import redirect_stdout
from io import StringIO
from edges import summarize

rows = [
    'waylanddrv:WAYLAND_WindowPosChanged hwnd 0xabc new_rects { window (-4,-4)-(956,1036)',
    'waylanddrv:wayland_surface_update_state_toplevel hwnd=0xabc window_state=0 current->state=0',
    'waylanddrv:pointer_handle_motion_internal hwnd=0xabc wayland_xy=959.00,108.00 screen_xy=955,104',
    'waylanddrv:pointer_handle_button hwnd=0xabc button=0x110 state=1',
    'message:spy_exit_message (0xdef) "PRIVATE" [0084] WM_NCHITTEST returned 00000001',
    'message:spy_exit_message (0xabc) "PRIVATE" [0084] WM_NCHITTEST returned 0000000b',
    'message:spy_enter_message (0xabc) "PRIVATE" [0020] WM_SETCURSOR sent from self wp=00000abc lp=0200000b',
    'waylanddrv:WAYLAND_SysCommand cmd=f000 hwnd=0xabc, f002, 0',
    'key:keyboard_handle_key hwnd=0xabc key=42 scan=0x2a state=0x1',
    'message:spy_enter_message (0xabc) "PRIVATE" [0010] WM_CLOSE sent from self wp=00000000 lp=00000000',
    'waylanddrv:WAYLAND_DestroyWindow 0xabc',
]
out = StringIO()
with redirect_stdout(out):
    summarize(f'{n}.000:0001:0002:trace:{row}' for n,row in enumerate(rows))
s = out.getvalue()
assert 'right_motion/press=1/1 root_hit_client/edge/other=0/1/0 cursor_edge/other=1/0' in s
assert 'other_hwnd_client/edge=1/0 size=1' in s and 'close_to_destroy_ms=1000' in s
assert 'PRIVATE' not in s and '0xabc' not in s
