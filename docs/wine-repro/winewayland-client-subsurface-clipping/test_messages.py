"""Check timing and redaction using synthetic Wine 11.23 messages."""
from contextlib import redirect_stdout
from io import StringIO
import unittest

from messages import summarize


class Messages(unittest.TestCase):
    def test_deadline_and_other_process(self):
        msg = 'hwnd 0xabcdef msg 1a (WM_SETTINGCHANGE) wp 123 lp 456'
        trace = [
            '  1.000:01:02:trace:loaddll:build_module Loaded private',
            '  2.000:04:05:trace:msg:peek_message got type 6 msg f (WM_PAINT) hwnd 0xabcdef wp 0 lp 0',
            '  5.000:01:03:trace:key:keyboard_handle_key serial=1 hwnd=0x5 key=1 scan=0x1 state=0x1',
            '  5.044:01:02:trace:msg:send_inter_thread_message ' + msg,
            '  5.045:01:03:trace:msg:send_inter_thread_message ' + msg,
            '  7.044:01:02:trace:msg:retrieve_reply ' + msg + ' got reply 0 (err=258)',
            '  7.045:04:05:trace:msg:retrieve_reply ' + msg + ' got reply 0 (err=258)',
            '  7.046:01:03:trace:msg:retrieve_reply hwnd (nil) msg 80000007 (hook) wp 0 lp 0 got reply 0 (err=258)',
        ]
        output = StringIO()
        with redirect_stdout(output):
            summarize(trace)
        text = output.getvalue()
        self.assertIn('replies=2 paired=1 status_timeout=2', text)
        self.assertIn('sender=first_load msg=0x1a kind=settingchange target=W1 seen_in=other status=0x102', text)
        self.assertIn('2044/2000', text)
        self.assertIn('keyboard_LL target=none', text)
        self.assertIn('2046/?', text)
        for token in ('0xabcdef', '123', '456', 'private'):
            self.assertNotIn(token, text)
