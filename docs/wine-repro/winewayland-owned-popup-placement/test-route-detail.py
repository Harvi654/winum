"""One physical key, one post, one foreign-looking destroy and one local."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy

report = runpy.run_path(str(Path(__file__).with_name('route-detail.py')))['report']
rows = [
    '1.000:01:aa:trace:waylanddrv:wayland_configure_window hwnd=0xabc frame_trial=align work=PRIVATE',
    '2.000:01:aa:trace:msg:peek_message got type 7 msg 100 (WM_KEYDOWN) hwnd 0xaaa wp 2e lp 1530001',
    '2.002:01:aa:trace:message:spy_enter_message (0xbbb) "PRIVATE" [0007] WM_SETFOCUS sent wp=0 lp=0',
    '2.003:01:aa:trace:msg:NtUserPostMessage hwnd 0xbbb msg 100 (WM_KEYDOWN) wp 2e lp 1530001',
    '2.004:01:aa:trace:msg:peek_message got type 6 msg 100 (WM_KEYDOWN) hwnd 0xbbb wp 2e lp 1530001',
    '3.000:01:aa:trace:waylanddrv:WAYLAND_SysCommand cmd=f060 hwnd=0xabc, f060, 0',
    '3.050:01:aa:trace:msg:send_inter_thread_message hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0',
    '3.060:02:bb:trace:message:spy_enter_message (0xdef) "PRIVATE" [0002] WM_DESTROY sent wp=0 lp=0',
    '4.050:01:aa:trace:msg:retrieve_reply hwnd 0xdef msg 2 (WM_DESTROY) wp 0 lp 0 got reply 0 (err=0)',
    '4.051:01:aa:trace:msg:send_inter_thread_message hwnd 0xbbb msg 2 (WM_DESTROY) wp 0 lp 0',
    '4.052:01:bb:trace:message:spy_enter_message (0xbbb) "PRIVATE" [0002] WM_DESTROY sent wp=0 lp=0',
    '4.053:01:aa:trace:msg:retrieve_reply hwnd 0xbbb msg 2 (WM_DESTROY) wp 0 lp 0 got reply 0 (err=0)',
    '4.100:01:aa:trace:waylanddrv:WAYLAND_DestroyWindow 0xabc',
]
out = StringIO()
with redirect_stdout(out):
    report(rows)
s = out.getvalue()
assert 'hardware_down W1' in s and 'focus W2' in s and 'post_call_down W2' in s and 'posted_queue_down W2' in s
assert 'elapsed_ms=1000 target=W3 main=0 local_spy=0 local_destroy=0' in s
assert 'elapsed_ms=2 target=W2 main=0 local_spy=2 local_destroy=1' in s
assert 'PRIVATE' not in s and '0x' not in s
