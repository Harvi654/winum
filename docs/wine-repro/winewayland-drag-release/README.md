# Is the button released after a window was dragged?

[drag-release.c](drag-release.c) drags a window at its right edge, its left edge, its right lower corner and its caption. It prints what GetAsyncKeyState() and GetKeyState() say at the messages of the drag and 0.4 seconds after the release, and which messages of the button came.

    x86_64-w64-mingw32-gcc -O2 -Wall -o drag-release.exe drag-release.c -lgdi32
    drag-release.exe self                                                       on Windows, it moves the mouse itself
    DISPLAY=:N ../winewayland-window-edges/edge-drag.py wine drag-release.exe   on Wayland, in a Weston that runs in the X server :N

## Results, 2026-12-28

x86_64 and i686 are the same. For the three that change the size:

| | WM_ENTERSIZEMOVE | during | WM_EXITSIZEMOVE | 0.4 s after | WM_(NC)LBUTTONUP |
| --- | --- | --- | --- | --- | --- |
| step4, Weston | down | down | **down** | **down** | 0 |
| with [winewayland-release-after-drag](../../../patches/candidates/winewayland-release-after-drag/README.md) | down | down | up | up | 1 |
| Wine's own loop: winum-11.23-2, winex11, Managed=N, x86_64 only | down | down | up | up | 0 |
| [Windows 10 and 11](../windows-measure-drag-2026-12-28/README.md) | down | down | up | up | 0 |

The caption: down after the release with step4, up with the patch and in Wine's own loop. On Wayland a move gives no WM_ENTERSIZEMOVE, on Windows and in Wine's own loop it does.

## A window of another process below, 2026-12-31

`drag-release.exe other` can't grow, so the pointer is over the window of the second process when the button goes up. A hook counts the releases of both. Wanted: one press, one release.

| | KWin 5.27.11 | Weston | labwc 0.7.1 |
| --- | --- | --- | --- |
| step18 | 4 of 4 | | |
| step20 | | | 1 of 4 |
| step21 | **1 of 4, two releases** | **1 of 4, two releases** | 1 of 4, two and three |
| step23, winewayland-lost-release-v3 | 4 of 4 | 4 of 4 | 4 of 4 |
| step24, winewayland-lost-release-v4 | 4 of 4 | 4 of 4 | 4 of 4 |

step24 is the same in all three as i686. **In current compositors,** [test-lost-release.yml](../../../.github/workflows/test-lost-release.yml): sway 1.12 has 1 of 4 with step21 and 4 of 4 with step23. labwc 0.20.3 has 2 of 4 with step21 and **0 of 4 with step23**: it tells nobody of the release, and the button stays down. A driver that ignores the release after an enter does the same in labwc 0.7.1, and with version 4 it has 4 of 4. **With step24 sway 1.12 and labwc 0.20.3 have 4 of 4,** run 53033732733, and with step26, run 53064461561. Without `other` it is 4 of 4 in KWin and Weston. In labwc only one of these drags happens, with step21 too.

**step6, 2026-12-28:** 4 of 4. The test says INVALID now if the drag itself didn't happen.

## The button is pressed again before the program knows that the resize is over, 2026-12-31

`drag-release.exe again`: the program is busy from WM_ENTERSIZEMOVE on. Meanwhile the button goes up, and is pressed for 1.5 s over the window of the other process. Wanted: that press is as long as it was.

| the second press, ms | KWin 5.27.11 | Weston | labwc 0.7.1 |
| --- | --- | --- | --- |
| step24, winewayland-lost-release-v4 | **799, 799, 798** | **799, 799, 800** | not valid |
| [winewayland-lost-release-v5](../../../patches/candidates/winewayland-lost-release-v5/README.md) | 1498, 1498, 1497 | 1499, 1499, 1499 | not valid |

labwc sends no size to a window that can't grow, so there is no WM_ENTERSIZEMOVE and nothing is late. With version 5 i686 is right too, 3 of 3 in KWin and Weston, and `other` is 4 of 4 in all three, x86_64 and i686.

## The right button is held during the resize

`drag-release.exe two`: right down, left down, left up, 0.6 s later right up. It is shown and not judged. Version 5, x86_64, 3 of 3 the same: the right button is held until it goes up in all three. Weston and labwc end the resize when the left one goes up, KWin when the last one does, so the left one is released there with the right one.
