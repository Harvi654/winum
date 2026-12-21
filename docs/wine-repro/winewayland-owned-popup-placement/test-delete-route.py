"""Check routing, time limit and redaction on synthetic messages."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy

summarize = runpy.run_path(str(Path(__file__).with_name('delete-route.py')))['summarize']
rows = [
    'message:spy_enter_message (0xabc) PRIVATE [0007] WM_SETFOCUS sent from self wp=0 lp=0',
    'msg:fn got type 7 msg 201 (WM_LBUTTONDOWN) hwnd 0xabc wp 1 lp 0',
    'msg:fn got type 7 msg 100 (WM_KEYDOWN) hwnd 0xabc wp 2e lp 1530001',
    'accel:NtUserTranslateAccelerator accel 0xabc, hwnd 0xabc, msg->hwnd 0xabc, msg->message 0100, wParam 0000002e, lParam 01530001',
    'accel:fn found accel for virt_key 002e (scan 0053)',
    'accel:fn , but incorrect SHIFT/CTRL/ALT-state',
    'message:spy_enter_message (0xabc) PRIVATE [0100] WM_KEYDOWN dispatched  wp=0000002e lp=01530001',
    'message:spy_enter_message (0xdef) PRIVATE [0007] WM_SETFOCUS sent from self wp=0 lp=0',
    'msg:fn got type 7 msg 101 (WM_KEYUP) hwnd 0xdef wp 2e lp c1530001',
]
out = StringIO()
with redirect_stdout(out):
    summarize(['1.000:0001:0002:trace:'+s for s in rows]+['2.000:0001:0002:trace:message:spy_enter_message (0xabc) PRIVATE [0111] WM_COMMAND sent from self wp=0000 lp=0'])
s = out.getvalue()
assert 'queue=2 lookup=1 match=1 modifier_mismatch=1' in s and 'command=0' in s
assert 'event=dispatched_down window=W1' in s and 'target=W2 focus=W2 click=W1' in s
assert 'PRIVATE' not in s and '0xabc' not in s
