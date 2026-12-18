"""Synthetic timing checks. Run with python3 -B test_pause.py."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from pause import MASK, compare, report


class Timing(unittest.TestCase):
    def test_comparison(self):
        samples = [(i*100, int(i >= 1), 'S', 'ntsync_schedule.isra.0') for i in range(-41, 120)]
        output = StringIO()
        with redirect_stdout(output):
            compare(samples, [(-1, 'queue'), (0, 'present'), (4000, 'release'), (8000, 'clip')], 0, 12000)
        before, first, second, after = output.getvalue().splitlines()
        self.assertIn('ntsync=40/40', before)
        self.assertIn('queue=1 present=0', before)
        self.assertIn('active_samples=1', first)
        self.assertIn('present=1 release=0', first)
        self.assertIn('release=1 clip=0', second)
        self.assertIn('clip=1', after)

    def test_wrap_and_independent_inputs(self):
        with TemporaryDirectory() as work:
            folder = Path(work)
            origin = MASK - 150
            (folder / 'leader.tsv').write_text(
                f'{origin} 0 R unknown\n{origin+100} 1 S futex_wait\n49 1 S futex_wait\n449 2 R unknown\n649\n')
            log = folder / 'test.log'
            with log.open('w') as stream:
                def trace(ms, text, pid='ab'):
                    t = (origin + ms) & MASK
                    print(f'{t//1000}.{t%1000:03d}:{pid}:01:trace:key:{text}', file=stream)
                trace(1, 'd3dkmt_swapchain_open Opened global 0xa swapchain 0x4/0x2 size x')
                trace(10, 'd3dkmt_swapchain_queue_present local 0x2 index 0')
                trace(30, 'd3dkmt_swapchain_acquire_image local 0x2 index 0x4')
                trace(100, 'keyboard_handle_key serial=1 hwnd=0x5 key=1 scan=0x1 state=0x1', 'cd')
                trace(120, 'keyboard_handle_key serial=2 hwnd=0x5 key=1 scan=0x1 state=0', 'cd')
                trace(300, 'present_opengl_swapchain toplevel 0x5 global 0xa index 0', 'cd')
                trace(310, 'd3dkmt_swapchain_acquire_image returning 0 index 0')
                trace(500, 'pointer_handle_button hwnd=0x5 button=0x110 state=1', 'cd')
            output = StringIO()
            with redirect_stdout(output):
                report(folder, log)
            summary = output.getvalue()
            self.assertIn('esc=1 clicks=1', summary)
            self.assertIn('Esc t_ms=100 window_ms=400 samples=2', summary)
            self.assertIn('start_delta_ms=-70 duration_ms=280', summary)
            self.assertIn('start_delta_ms=-90 duration_ms=290', summary)
            self.assertIn('left t_ms=500 window_ms=300 samples=1', summary)
            self.assertNotIn('hwnd', summary)


if __name__ == '__main__':
    unittest.main()
