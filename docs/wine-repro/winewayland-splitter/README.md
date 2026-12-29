# A border between two panes is dragged

Inventor 2027 on step10, 2026-12-29, DirectX 11 and 12: the edge of the model tree on the left can't be taken with the mouse any more. On step5, step7 and step8 it could, but only its upper 128 points. The reason is a layered window 5 points wide, see [layered-size](../winewayland-layered-size/README.md).

splitter.exe has a border in seven ways: drawn by the main window, a child window, a child window that clips the mouse, a pane with a sizing frame, a child window with a layered picture that is moved, and one next to a static control.

    x86_64-w64-mingw32-gcc -O2 -o splitter.exe splitter.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 splitter.py wine splitter.exe

**step5, step7 and step10 have all six right** (KWin 5.27.11, x86_64, 2026-12-29). So it isn't an ordinary border that fails.

**2026-12-29, R105.** The program now also judges the messages, not only where the border ends, and has an exit code. splitter.py is INVALID if a way is missing. New is the seventh way, mode 6: a layered window 5 points wide lies on the border, made 5x3 with a picture and then as high as the pane with a second one, as Inventor does it.

| | step10 | with [win32u-narrow-shape](../../../patches/candidates/win32u-narrow-shape/README.md) and the other corrections |
| --- | --- | --- |
| modes 0 to 5 | right | right |
| mode 6 | **wrong:** no message of the mouse at all | right, 300 to 450 |

This is the fault that the maintainer saw in Inventor, without Inventor.
