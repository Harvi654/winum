"""Check frame measurements and privacy with synthetic driver events."""
from contextlib import redirect_stdout
from io import StringIO
from resize import summarize

w = '(-4,-4)-(1916,1036)'
rows = [
    'WAYLAND_SysCommand cmd=f030 hwnd=0xabc, f030, 0',
    f'WAYLAND_WindowPosChanged hwnd 0xabc new_rects {{ window {w}, client (0,0)-(1920,1078), visible {w} }} after (nil) flags 40000420',
    f'wayland_win_data_get_config window={w} style=0x11cf0000',
    'wayland_win_data_create_wayland_surface hwnd=0xabc surface=0x123=>0x123',
    'wayland_surface_update_state_toplevel hwnd=0xabc window_state=0x1 processing->state=0x1',
    'WAYLAND_SetWindowText hwnd=0xabc text=PRIVATE',
    'keyboard_handle_key hwnd=0xabc key=42 scan=0x2a state=0x1',
    'WAYLAND_SysCommand cmd=f000 hwnd=0xabc, f001, 0',
    'keyboard_handle_key hwnd=0xabc key=42 scan=0x2a state=0x1',
    'WAYLAND_DestroyWindow 0xabc',
    'keyboard_handle_key hwnd=0xabc key=42 scan=0x2a state=0x1',
]
out = StringIO()
with redirect_stdout(out):
    summarize('1.000:0001:0002:trace:waylanddrv:' + row for row in rows)
text = out.getvalue()
assert 'mark=1 commands=max' in text and 'mark=2 commands=size' in text
assert text.count('insets=4,4,-4,-42 max=1 thick=1 resizable=1') == 2
assert 'mark=3 no_root' in text
assert 'PRIVATE' not in text and '0xabc' not in text

frame = [
    'waylanddrv:wayland_configure_window hwnd=0xabc frame_trial=keep work=(0,0)-(1920,1040)',
    'waylanddrv:wayland_surface_reconfigure_geometry hwnd=0xabc geometry=(4,4)-(1924,1044)',
    'win:set_raw_window_pos hwnd 0xabc, rect (-4,-4)-(1916,1036), flags 0x636, internal 0',
    'win:calc_ncsize hwnd 0xabc old win (-4,-4)-(1924,1084) old client (0,0)-(1920,1078) new win (-4,-4)-(1916,1036) new client (0,0)-(1920,1078)',
    'message:spy_exit_message   (0xabc) "PRIVATE" [0084] WM_NCHITTEST returned 0000000a',
    'message:spy_exit_message   (0xabc)  DefWindowProc: [0084] WM_NCHITTEST returned 0000000a',
    'message:spy_exit_message   (0xdef) "PRIVATE" [0084] WM_NCHITTEST returned 00000011',
]
out = StringIO()
with redirect_stdout(out):
    summarize('1.000:0001:0002:trace:' + row for row in frame + ['waylanddrv:' + r for r in rows])
text = out.getvalue()
assert 'raw=-4,-4/1920x1040 flags=0x636' in text
assert 'client=0,0/1920x1078->0,0/1920x1078' in text
assert text.count('root_hits=edge:1 other_window_edges=1') == 1
assert 'PRIVATE' not in text and '0xabc' not in text
assert 'frame_trial=keep' in text and 'last_geometry=4,4/1920x1040' in text
