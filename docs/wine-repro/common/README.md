# cases.py

Counts the cases for the tests that look at the screen (Codex's twelfth review, R89). The program says how many cases there are and numbers them. A test is only **PASSED** if each of them was measured and is right. A missing case, one that comes twice, one that couldn't be measured, no output at all or a program that ends too early makes it **INVALID**, exit code 3, which is neither right nor wrong. **FAILED** is 1.

Used by ancestor-clip, frame-switch, edge-drag, on-screen, drag-release, dialog-owner, owner-circle and present-race. child-order and hit-paths still count in their own way.

# marker.py, test_tools.py, watchdog.h

marker.py finds a test window on the screen by a yellow square of 16x16 that the program paints at 0,0. So a picture is judged at its place, and a picture of the right size in the wrong place is wrong. Used by present-two, present-failed and ulw-failed.

test_tools.py tests marker.py, cases.py, layer-report.py and place-report.py with made-up pictures and logs: something is missing, comes twice, is in the wrong place, calls within calls, a handle that is used again. `python3 docs/wine-repro/common/test_tools.py`, 10 tests. R123 of the [review of step15](../../compatibility/review-step15.md).

watchdog.h ends a program for Windows that takes too long, with a line that says INVALID.
