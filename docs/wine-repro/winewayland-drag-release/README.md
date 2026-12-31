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

step24 is the same in all three as i686. **In current compositors,** [test-lost-release.yml](../../../.github/workflows/test-lost-release.yml): sway 1.12 has 1 of 4 with step21 and 4 of 4 with step23. labwc 0.20.3 has 2 of 4 with step21 and **0 of 4 with step23**: it tells nobody of the release, and the button stays down. A driver that ignores the release after an enter does the same in labwc 0.7.1, and with version 4 it has 4 of 4. **With step24 sway 1.12 and labwc 0.20.3 have 4 of 4,** run 53033732733. Without `other` it is 4 of 4 in KWin and Weston. In labwc only one of these drags happens, with step21 too.

**step6, 2026-12-28:** 4 of 4. The test says INVALID now if the drag itself didn't happen.
