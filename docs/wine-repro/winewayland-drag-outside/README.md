# The mouse outside of the window while a button is held

drag-out.exe presses the button in a window of 200x100, with and without SetCapture, and asks where the pointer is outside of it.

    x86_64-w64-mingw32-gcc -O2 -o drag-out.exe drag-out.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 drag-out.py wine drag-out.exe

`drag-out.exe windows` moves the mouse itself, with SetCursorPos and SendInput. Not run on Windows yet.

x86_64, 2026-12-30, GetCursorPos and the message say the same:

| Mouse at | step13, Weston 13 | with [winewayland-drag-outside](../../../patches/candidates/winewayland-drag-outside/README.md), Weston 13 and KWin 5.27.11 |
| --- | --- | --- |
| 450,240, right of the window | **399,240** | 450,240 |
| 260,150, above | **260,200** | 260,150 |
| 100,240, left | **200,240** | 100,240 |
| 560,330, in another window | **399,299** | 560,330 |
| 250,230, back inside | 250,230 | 250,230 |

With SetCapture all messages go to the window that has it. Without, they go to the window that is below. Only over the other window Weston has the main window instead of the other one, KWin the right one: Weston keeps the pointer with the surface where the button was pressed. Not corrected.

KWin 5.27.11 gives the pointer to another surface of the same toplevel in the middle of a drag, so there most drags were right before as well, and our tests on it didn't find this. The KWin of the maintainer doesn't seem to do that, from the video of 2026-12-30.
