"""Synthetic wait attribution without an AutoCAD session."""
from contextlib import redirect_stdout
from io import StringIO
import unittest

from waits import summarize


class Waits(unittest.TestCase):
    def test_repeated_waits_after_original_cutoff(self):
        lines = ['  1.000:01:02:trace:loaddll:build_module Loaded private',
                 '  5.000:01:03:trace:key:keyboard_handle_key serial=1 hwnd=0x5 key=1 scan=0x1 state=0x1']
        for t in (6, 8, 28):
            lines.append(f'{t}.000:01:02:trace:sync:NtWaitForMultipleObjects type 1, alertable 0, '
                         'handles {0xabcd}, timeout (infinite)')
            if t == 28:
                lines.append('29.999:01:04:trace:sync:NtSetEvent handle 0xabcd, prev_state 0')
            else:
                lines.append(f'{t}.500:09:04:trace:sync:NtSetEvent handle 0xabcd, prev_state 0')
            lines.append(f'{t+2}.000:01:02:trace:sync:NtWaitForMultipleObjects -> 0')
        output = StringIO()
        with redirect_stdout(output):
            summarize(lines)
        text = output.getvalue()
        self.assertIn('mode=any slots=1 limit=infinite result=0x0', text)
        self.assertIn('long_calls=3 with_signal=1', text)
        self.assertIn('1000/2000 3000/2000 23000/2000', text)
        self.assertNotIn('abcd', text)

    def test_overlap(self):
        log = [
            '  1.000:01:02:trace:loaddll:build_module Loaded private',
            '  1.001:01:02:trace:wgl:create_opengl_swapchain toplevel 0x2 hwnd 0x3',
            '  4.900:01:02:trace:sync:NtWaitForSingleObject handle 0xabc, alertable 0, timeout (infinite)',
            '  5.000:01:03:trace:key:keyboard_handle_key serial=1 hwnd=0x5 key=1 scan=0x1 state=0x1',
            '  5.100:01:02:trace:sync:NtWaitForSingleObject -> 0',
            '  5.250:01:02:trace:waylanddrv:wayland_restack_client_surfaces hwnd=0x1 serial=3 windows=4',
            '  5.300:01:02:trace:sync:NtWaitForMultipleObjects type 1, alertable 0, handles {0xabc}, timeout 0',
            '  9.100:01:02:trace:sync:NtWaitForMultipleObjects -> 0x102',
            ' 17.100:01:02:trace:sync:NtWaitForSingleObject handle 0x123, alertable 0, timeout (infinite)',
        ]
        output = StringIO()
        with redirect_stdout(output):
            summarize(log)
        text = output.getvalue()
        self.assertIn('role=first_load+gl_owner+restack', text)
        self.assertIn('sum_ms=3800 max_slice_ms=3700 top=multi/0x102/3700ms restacks=1', text)
        self.assertIn('offset_s=+4 returns=1 timeout=1', text)
        self.assertNotIn('0xabc', text)
        self.assertNotIn('private', text)


if __name__ == '__main__':
    unittest.main()
