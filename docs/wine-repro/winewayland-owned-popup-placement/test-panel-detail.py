"""Synthetic traces only. Keep app identifiers and unrelated keystrokes private."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy

summarize = runpy.run_path(str(Path(__file__).with_name('panel-detail.py')))['summarize']
rows = [
    'waylanddrv:WAYLAND_WindowPosChanged hwnd 0xabc new_rects { window (-4,-4)-(1916,1036), client (0,0)-(1912,1032), visible (-4,-4)-(1916,1036) }',
    'waylanddrv:wayland_surface_reconfigure_size hwnd=0xabc size=1920x1040',
    'vulkan:wayland_vulkan_surface_create 0x111/0x999 0x101 0x202',
    'waylanddrv:wayland_client_surface_update 0x111/0x999',
    'waylanddrv:wayland_surface_reconfigure_client hwnd=0xabc rect=(6,218)-(1914,1034)',
    'waylanddrv:wayland_opengl_surface_create client=0x222/0x888 format=1',
    'waylanddrv:wayland_client_surface_update 0x222/0x888',
    'clientclip:wayland_client_surface_update remote bounds visible',
    'waylanddrv:wayland_surface_reconfigure_client hwnd=0xabc rect=(4,216)-(1916,1007)',
    'openflash:fn place child=0x111 remote=0 mapped=0 rect=(6,218)-(1914,1034)',
    'openflash:fn place child=0x222 remote=1 mapped=1 rect=(4,216)-(1916,1222)',
    'openflash:fn commit root=0xabc',
    'key:keyboard_handle_key serial=1 hwnd=0xabc key=42 scan=0x2a state=0x1',
    'msg:fn got type 7 msg 201 (WM_LBUTTONDOWN) hwnd 0x123 wp 1 lp 0',
    'msg:fn got type 7 msg 100 (WM_KEYDOWN) hwnd 0x123 wp 2e lp 1530001',
    'msg:fn dropping msg 100',
    'key:fn Translating key PRIVATE (0031), scancode 0002',
]
out = StringIO()
with redirect_stdout(out):
    summarize('  1.010:0001:0002:trace:'+line for line in rows)
text = out.getvalue()
assert 'L1 api=VK last_dest=(6,218)-(1914,1034)' in text
assert 'R2 api=GL last_dest=(4,216)-(1916,1007)' in text
assert 'size=1920x1040' in text and 'possible_drops=1' in text and 'same_last_click=1' in text
assert 'PRIVATE' not in text and '0xabc' not in text and '0x123' not in text
assert 'create_calls_vk=1 create_calls_gl=1' in text
