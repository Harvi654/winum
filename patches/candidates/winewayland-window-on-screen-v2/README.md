# A window comes back on the screen when the pointer finds it outside, v2

Status: **trial**, waits for review. Not in patches/series. In step6. After winewayland-crop-moves-clients. [v1](../winewayland-window-on-screen/README.md) says what it is for, and stays as it was reviewed.

## Why v2

Codex's twelfth review, R82: the driver asks the thread of the window to move it, and told it where the pointer had been. A program that is busy gets to it later. By then the pointer may be somewhere else, or a button may be held.

Measured with [on-screen.exe](../../../docs/wine-repro/winewayland-window-edges/README.md), Weston, 8 cases:

| Case | v1 (step5) | v2 |
| --- | --- | --- |
| the pointer stays over the outer part, also with a busy program | moved | moved |
| it has gone to the inner part, has left the window, or a button is held, before the program gets to it | **moved, 3 of 3** | not moved |
| the program doesn't let the window be moved, 14 movements of the mouse | asked **14** times | asked once |
| the same, the pointer comes back a second time | **28** times | twice |

v1 3 of 8, v2 **8 of 8**, x86_64 and i686.

Now the message has no point. When it is handled, the driver looks again where the pointer is, whether a button is held and whether the window may be moved.

edge-drag.exe at -8,-8, 1000,600 and 200,200: 8 of 8, as with v1, x86_64 and i686.

## Open

- **A window that is larger than the screen** (R83): the side under the pointer is moved in, and the other one goes out by that. One move each time the pointer crosses from one side to the other, none in between. Read in the source, not measured.
- **Monitors that don't form a rectangle** (R83): the check is against the box around all of them, as Wine's server holds the pointer in this box too. In a corner that no monitor covers a window gets the mouse, so it doesn't need the move. Windows wouldn't let the pointer get there. Read in the source, not measured with two monitors.
- The other points of v1, except the last one.
