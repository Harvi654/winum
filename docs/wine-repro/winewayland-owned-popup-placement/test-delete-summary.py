"""Trace records can repeat. Exclude keypad Delete and Ctrl+Backspace."""
from pathlib import Path
import runpy

summary = runpy.run_path(str(Path(__file__).with_name('delete-summary.py')))['summarize']
rows = [
    'key:keyboard_handle_key serial=1 hwnd=0xabc key=111 scan=0x153 state=0x1',
    'key:keyboard_handle_key serial=2 hwnd=0xabc key=111 scan=0x153 state=0',
    'msg:fn got type 7 msg 100 (WM_KEYDOWN) hwnd 0xabc wp 2e lp 1530001',
    'msg:fn got type 7 msg 100 (WM_KEYDOWN) hwnd 0xabc wp 2e lp 1530001',
    'msg:fn got type 7 msg 100 (WM_KEYDOWN) hwnd 0xabc wp 2e lp 530001',
    'key:NtUserTranslateMessage Translating key VK_DELETE (002e), scancode 4153',
    'msg:fn got type 3 msg 102 (WM_CHAR) hwnd 0xabc wp 7f lp 1530001',
    'message:spy_enter_message (0xabc) PRIVATE [0102] WM_CHAR sent wp=007f lp=000e0001',
    'message:spy_enter_message (0xabc) PRIVATE [0102] WM_CHAR dispatched wp=007f lp=01530001',
    'message:spy_enter_message (0xabc) PRIVATE [0101] WM_KEYUP dispatched wp=002e lp=c1530001',
]
assert summary('1.000:0001:0002:trace:'+s for s in rows) == (
    'physical_down=1 physical_up=1 queue_down=2 queue_up=0 translate=1 '
    'queue_del_char=1 proc_down=0 proc_up=1 proc_del_char=1')
