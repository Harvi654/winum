from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy

report = runpy.run_path(str(Path(__file__).with_name('delete-api.py')))['report']
rows = [
    '1.000:01:aa:trace:msg:peek_message got type 7 msg 100 (WM_KEYDOWN) hwnd 0xaaa wp 2e lp 1530001',
    '1.001:01:bb:trace:keyboard:NtUserMapVirtualKeyEx code 46, type 2, layout 0xabc.',
    '1.002:01:aa:trace:keyboard:NtUserMapVirtualKeyEx code 46, type 2, layout 0xabc.',
    '1.003:01:aa:trace:keyboard:NtUserMapVirtualKeyEx returning 0x0000',
    '1.004:01:aa:trace:keyboard:NtUserToUnicodeEx virt 0x2e, scan 0x53, state 0xabc',
    '1.005:01:aa:trace:keyboard:NtUserToUnicodeEx ret 1, str PRIVATE.',
    '2.000:01:aa:trace:keyboard:NtUserToUnicodeEx virt 0x2e, scan 0x53, state 0xabc',
]
out = StringIO()
with redirect_stdout(out):
    report(rows)
s = out.getvalue()
assert 'keyboard_trace=1 map_char=1 map_char_zero=1' in s and 'unicode=1 unicode_zero=0 unicode_nonzero=1' in s
assert 'PRIVATE' not in s and '0xabc' not in s
