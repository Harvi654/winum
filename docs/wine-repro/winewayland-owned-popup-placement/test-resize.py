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
