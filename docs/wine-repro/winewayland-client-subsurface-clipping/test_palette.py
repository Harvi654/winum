"""Saved-run palette correlation and output privacy."""
from contextlib import redirect_stdout
from io import StringIO
import unittest

from palette import summarize


class Palette(unittest.TestCase):
    def test_whole_run(self):
        log = ['  1.000:01:02:trace:loaddll:build_module Loaded private',
               '  1.001:04:05:trace:loaddll:build_module Loaded L"X:/private/msedgewebview2.exe" at 0x1234']
        def pair(t, target):
            msg = f'hwnd {target} msg 310 (WM_PALETTEISCHANGING) wp 1234 lp 0'
            log.append(f'{t}.000:01:02:trace:msg:send_inter_thread_message ' + msg)
            log.append(f'{t+2}.000:01:02:trace:msg:retrieve_reply ' + msg + ' got reply 0 (err=258)')
        pair(2, '0xdef')
        log.append('  5.000:01:03:trace:key:keyboard_handle_key serial=1 hwnd=0x5 key=1 scan=0x1 state=0x1')
        for t, hwnd in zip((6, 8, 10, 12), ('0xabc', '0xdef', '0x987', '0x456')):
            pair(t, hwnd)
        pair(60, '0xabc')
        log.append('63.000:04:05:trace:msg:peek_message got type 6 msg f (WM_PAINT) hwnd 0xabc wp 0 lp 0')
        output = StringIO()
        with redirect_stdout(output):
            summarize(log)
        text = output.getvalue()
        self.assertIn('timeouts=4 timeout_ms=8000 startup_timeouts=4 distinct_wparam=1', text)
        self.assertIn('W1 before=0 first10=1 later=1 dequeued_in=webview', text)
        self.assertIn('W2 before=1 first10=1 later=0 dequeued_in=unknown', text)
        for token in ('0xabc', '1234', 'private'):
            self.assertNotIn(token, text)
