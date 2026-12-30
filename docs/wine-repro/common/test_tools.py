#!/usr/bin/env python3
"""Do the tools say so if something is missing or in the wrong place? python3 test_tools.py. AI-assisted (Claude), LGPL-2.1-or-later.

The logs are made up here, from no program."""
import contextlib
import importlib.util
import io
import os
import sys
import tempfile
import unittest

import numpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cases
import marker


def run(name, *lines):
    """What a report prints for these lines of a log."""
    with tempfile.TemporaryDirectory() as directory:
        path = os.path.join(directory, "inventor-1.log")
        with open(path, "w") as file:
            file.write("".join(f"{i + 1}.000:0010:{line}\n" for i, line in enumerate(lines)))
        spec = importlib.util.spec_from_file_location("tool", os.path.join(HERE, "..", "winewayland-inventor", name))
        argv, sys.argv = sys.argv, [name, path]
        try:
            with contextlib.redirect_stdout(io.StringIO()) as out:
                spec.loader.exec_module(importlib.util.module_from_spec(spec))
        finally:
            sys.argv = argv
        return out.getvalue()


class Marker(unittest.TestCase):
    def setUp(self):
        self.pixels = numpy.zeros((200, 300, 3), int)

    def fill(self, x, y, width, height, color):
        self.pixels[y:y + height, x:x + width] = color

    def test_place(self):
        self.assertIsNone(marker.origin(self.pixels))
        self.fill(30, 40, 16, 16, marker.YELLOW)
        self.assertEqual(marker.origin(self.pixels), (30, 40))
        self.fill(34, 44, 8, 8, (0, 0, 0))              # the cursor over it
        self.assertEqual(marker.origin(self.pixels), (30, 40))

    def test_two_or_a_part(self):
        self.fill(30, 40, 16, 16, marker.YELLOW)
        self.fill(200, 40, 16, 16, marker.YELLOW)
        self.assertIsNone(marker.origin(self.pixels))
        self.pixels[:] = 0
        self.fill(30, 0, 16, 9, marker.YELLOW)          # the rest is outside of the screen
        self.assertIsNone(marker.origin(self.pixels))

    def test_right_number_wrong_place(self):
        self.fill(110, 60, 50, 50, (0, 200, 0))
        self.assertEqual(marker.share(self.pixels, (110, 60, 50, 50), (0, 200, 0)), 1)
        self.assertLess(marker.share(self.pixels, (100, 60, 50, 50), (0, 200, 0)), .9)
        self.assertEqual(marker.share(self.pixels, (-1, 60, 50, 50), (0, 200, 0)), 0)
        self.assertLess(marker.share(self.pixels, (280, 60, 50, 50), (0, 0, 0)), .5)


class Cases(unittest.TestCase):
    def finish(self, code, *results):
        result = cases.Cases(3)
        with contextlib.redirect_stdout(io.StringIO()):
            for number, good in results:
                result.judge(number, "x", good) if good is not None else result.invalid(number, "x", "")
            return result.finish(code)

    def test_verdict(self):
        self.assertEqual(self.finish(0, (1, True), (2, True), (3, True)), 0)
        self.assertEqual(self.finish(0, (1, True), (2, False), (3, True)), 1)
        for bad in ([(1, True), (2, True)], [(1, True), (2, True), (2, True), (3, True)], [(1, True), (2, None), (3, True)],
                    [(1, True), (2, True), (3, True), (4, True)], []):
            self.assertEqual(self.finish(0, *bad), 3, bad)
        self.assertEqual(self.finish(53, (1, True), (2, True), (3, True)), 3)


def call(tid, hwnd, width):
    return (f"{tid}:trace:win:NtUserUpdateLayeredWindow ulw-call window {hwnd} size_present 1 requested {width}x600 position_present 0 source_dc_present 1 "
            f"source_is_window 0 bitmap {width}x600 source_point 0,0 dirty_present 0 dirty (0,0)-(0,0) flags 0x2 alpha 255 previous (0,0)-(5,3) resulting (0,0)-({width},600)")


def ret(tid, hwnd, value):
    return f"{tid}:trace:win:NtUserUpdateLayeredWindow ulw-return window {hwnd} return_value {value}"


class Layers(unittest.TestCase):
    def test_nested(self):
        text = run("layer-report.py", call("0020", "0xa", 5), call("0020", "0xb", 6), ret("0020", "0xb", 0), ret("0020", "0xa", 1))
        first, second = text.split("-- window ")[1:]
        self.assertIn("given 5x600", first)
        self.assertIn("returned 1", first)
        self.assertIn("given 6x600", second)
        self.assertIn("returned 0", second)
        self.assertNotIn("NOT RETURNED", text)

    def test_two_threads_same_window(self):
        text = run("layer-report.py", call("0020", "0xa", 5), call("0024", "0xa", 6), ret("0020", "0xa", 0), ret("0024", "0xa", 1))
        self.assertRegex(text, "given 5x600.*returned 0")
        self.assertRegex(text, "given 6x600.*returned 1")

    def test_missing(self):
        text = run("layer-report.py", call("0020", "0xa", 5), call("0020", "0xb", 6), ret("0020", "0xa", 1))
        self.assertRegex(text, "given 5x600.*returned 1")
        self.assertRegex(text, "given 6x600.*NOT RETURNED")
        self.assertRegex(run("layer-report.py", call("0020", "0xa", 5)), "NOT RETURNED")


def changed(hwnd, x, y, width, height):
    return f"0020:trace:waylanddrv:WAYLAND_WindowPosChanged hwnd {hwnd} new_rects {{ window ({x},{y})-({x + width},{y + height}) }} after 0 flags 00001837"


SCREEN = changed("0x1", 0, 0, 1920, 1080)


def toplevel(hwnd):
    return f"0020:trace:waylanddrv:wayland_surface_update_state_toplevel hwnd={hwnd} state"


def part(hwnd, owner):
    return f"0020:trace:waylanddrv:wayland_surface_make_subsurface hwnd={hwnd} subsurface owner={owner}"


def destroy(hwnd):
    return f"0020:trace:waylanddrv:WAYLAND_DestroyWindow {hwnd}"


class Places(unittest.TestCase):
    def test_reused_handle(self):
        text = run("place-report.py", SCREEN, changed("0xa", 5, 5, 20, 20), toplevel("0xa"), changed("0xb", 5, 25, 100, 90), part("0xb", "0xa"), destroy("0xb"), destroy("0xa"),
                   changed("0xb", 7, 7, 70, 70), changed("0xa", 9, 9, 30, 30), toplevel("0xa"))
        first, second = text.split("own window ")[1:]
        self.assertIn("20x20 at 5,5", first)
        self.assertIn("on it: 1", first)
        self.assertIn("part 100x90 at 5,25", first)     # not the size of the later window with this handle
        self.assertIn("30x30 at 9,9", second)
        self.assertIn("on it: 0", second)

    def test_other_owner(self):
        text = run("place-report.py", SCREEN, changed("0xa", 5, 5, 20, 20), toplevel("0xa"), changed("0xc", 50, 5, 21, 21), toplevel("0xc"), changed("0xb", 5, 25, 100, 90),
                   part("0xb", "0xa"), part("0xb", "0xc"), changed("0xb", 50, 26, 100, 90))
        first, second = text.split("own window ")[1:]
        self.assertIn("part 100x90 at 5,25", first)     # where it was when it was there
        self.assertIn("part 100x90 at 50,26", second)

    def test_empty(self):
        self.assertIn("no trace", run("place-report.py"))


if __name__ == "__main__":
    unittest.main()
