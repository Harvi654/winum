"""Check nested replies, missing counterpart, process isolation and redaction."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy

report = runpy.run_path(str(Path(__file__).with_name('reply-detail.py')))['report']
rows = [
    '1.000:01:aa:trace:waylanddrv:wayland_configure_window hwnd=0xabc frame_trial=align work=PRIVATE',
    '2.000:01:aa:trace:msg:peek_message got type 7 msg 100 (WM_KEYDOWN) hwnd 0xabc wp 2e lp 1530001',
    '2.010:01:aa:trace:msg:peek_message got type 6 msg 101 (WM_KEYUP) hwnd 0xabc wp 2e lp 530001',
    '3.000:01:aa:trace:waylanddrv:WAYLAND_SysCommand cmd=f060 hwnd=0xabc, f060, 0',
    '3.050:01:aa:trace:msg:send_inter_thread_message hwnd 0xdef msg 10 (WM_CLOSE) wp 0 lp 0',
    '3.060:02:bb:trace:msg:peek_message got type 1 msg 10 (WM_CLOSE) hwnd 0xdef wp 0 lp 0',
    '3.070:01:bb:trace:msg:peek_message got type 1 msg 10 (WM_CLOSE) hwnd 0xdef wp 0 lp 0',
    '3.080:01:aa:trace:msg:send_inter_thread_message hwnd 0xdef msg e (WM_GETTEXTLENGTH) wp 0 lp 0',
    '3.100:01:aa:trace:msg:retrieve_reply hwnd 0xdef msg e (WM_GETTEXTLENGTH) wp 0 lp 0 got reply 3 (err=0)',
    '4.000:01:bb:trace:message:spy_exit_message (0xdef) "PRIVATE" [0010] WM_CLOSE returned 0000',
    '4.050:01:aa:trace:msg:retrieve_reply hwnd 0xdef msg 10 (WM_CLOSE) wp 0 lp 0 got reply 0 (err=0)',
    '4.055:01:aa:trace:msg:retrieve_reply hwnd 0xdef msg 10 (WM_CLOSE) wp 0 lp 0 got reply 0 (err=0)',
    '4.100:01:aa:trace:waylanddrv:WAYLAND_DestroyWindow 0xabc',
]
out = StringIO()
with redirect_stdout(out):
    report(rows)
s = out.getvalue()
assert 'down/up=7:1/0' in s and 'paired=2 unpaired_replies=1 long_pairs=1' in s, s
assert 'msg=0010 send_to_reply_ms=1000 status=0 local_matches=1 receive_ms=20 possible_return_ms=950' in s, s
assert 'PRIVATE' not in s and '0xdef' not in s
