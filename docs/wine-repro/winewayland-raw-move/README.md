# A program moves the mouse while its window appears

user32 input, line 3221 "Unexpected cursor movement", fails in KWin more often with the consolidated series than with Wine 11.23: 19 of 19 runs against 3 of 4 (R155 of the [review of step26](../../compatibility/review-step26.md)). raw-move.c does what that test does, without what runs before it, and writes down where the mouse is. The real pointer is put to a place first.

    xdotool mousemove 640 400; wine raw-move.exe [full]

`full` shows a window that fills the screen first and closes it, as an earlier test of Wine does.

2027-01-01, KWin 5.27.11 nested in X, 1280x800, x86_64, 17 rounds. Wrong are:

| Real pointer at | | Wine 11.23 | step24 | step26 with the new versions |
| --- | --- | --- | --- | --- |
| 640,400, where KWin puts small windows | | 9 (3 runs) | 9 | 9 (3 runs) |
| 1200,780 | | 0 | not run | 0 |
| 640,400 | full | **9, 0, 0** | not run | **9, 9, 9** |
| 1200,780 | full | 0 | 0 | 0 |
| 640,400, Weston 13 | | 0 | not run | 0 |

**With the same place of the pointer the results are the same, to the point.** It is a fault of Wine 11.23 with a small window that appears below the real pointer: the move of the program counts again with each window, by 5, 10, 15 up to 50.

What differs is the place, and only after the full window. In the two runs of Wine 11.23 without the failure the full window had the mouse at **1,1**, in all others with the pointer at 640,400 it had it at 640,400, where it is. That is the picture of a window that fills the screen and is taken for a small one at first, which [winewayland-initial-state](../../../patches/candidates/winewayland-initial-state-v2/README.md) corrects. So the earlier explanation holds: **the patch makes the start right, and the old fault is then met each time.**

Open: the old fault itself, a move of the program that counts twice. Not ours, nothing is changed for it here. Only KWin 5.27 showed it.
