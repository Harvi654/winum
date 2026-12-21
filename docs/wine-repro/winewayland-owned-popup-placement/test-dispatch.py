"""A sender spy entry is not a receive, even within the same process."""
from contextlib import redirect_stdout
from io import StringIO
from dispatch import hint, report

assert hint(' (0x123) L"{Chrome_Widget}" [0002] WM_DESTROY') == 'Chrome_'
assert hint(' (0x123) "PRIVATE" [0002] WM_DESTROY') == '?'
rows = [
    '1.000:01:aa:trace:waylanddrv:wayland_configure_window hwnd=0xabc frame_trial=align work=PRIVATE',
    '2.000:01:aa:trace:msg:peek_message got type 7 msg 100 (WM_KEYDOWN) hwnd 0xaaa wp 2e lp 1530001',
    '2.001:01:aa:trace:message:spy_enter_message (0xaaa) "PRIVATE" [0290] WM_IME_KEYDOWN sent from self wp=0000002e lp=01530001',
    '2.002:01:aa:trace:msg:NtUserPostMessage hwnd 0xaaa msg 100 (WM_KEYDOWN) wp 2e lp 1530001',
    '2.003:01:aa:trace:message:spy_enter_message (0xbbb) "{Edit}" [0007] WM_SETFOCUS sent wp=0 lp=0',
    '2.004:01:aa:trace:msg:peek_message got type 6 msg 100 (WM_KEYDOWN) hwnd 0xaaa wp 2e lp 1530001',
    '3.000:01:aa:trace:waylanddrv:WAYLAND_SysCommand cmd=f060 hwnd=0xabc, f060, 0',
    '3.049:01:aa:trace:message:spy_enter_message (0xdef) "{Chrome_Widget}" [0002] WM_DESTROY sent from tid 00aa wp=0 lp=0',
    '3.050:01:aa:trace:msg:send_inter_thread_message hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0',
    '3.060:02:bb:trace:msg:peek_message got type 5 msg 2 (WM_DESTROY) hwnd 0xdef wp 0 lp 0',
    '4.050:01:aa:trace:msg:retrieve_reply hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0 got reply 0 (err=0)',
    '4.100:01:aa:trace:waylanddrv:WAYLAND_DestroyWindow 0xabc',
]
for external in (0,1):
    out = StringIO()
    with redirect_stdout(out):
        report(r for r in rows if external or 'type 5' not in r)
    s = out.getvalue()
    assert 'same/other_thread_post=1/0 ime_down/up=1/0' in s and 'focus_hint=Edit hardware/posted=1/1' in s, s
    assert f'elapsed_ms=1000 class_hint=Chrome_ sender_spy=1 receive_local/external=0/{external}' in s, s
    assert 'PRIVATE' not in s and '0x' not in s

from tempfile import TemporaryDirectory
from pathlib import Path
from dispatch import load_map
with TemporaryDirectory() as folder:
    path = Path(folder)/'owners.local'
    path.write_text('0000000000000DEF webview2 chrome\n0xdef webview2 chrome\n0xdef private private\n')
    out = StringIO()
    with redirect_stdout(out):
        report(rows,load_map(path))
    assert 'observed_process/class=webview2/chrome' in out.getvalue()
    path.write_text('00000DEF webview2 chrome\n0xdef acad other\n')
    out = StringIO()
    with redirect_stdout(out):
        report(rows,load_map(path))
    assert 'observed_process/class=ambiguous' in out.getvalue()
