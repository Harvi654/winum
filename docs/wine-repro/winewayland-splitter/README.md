# A border between two panes is dragged

Inventor 2027 on step10, 2026-12-29, DirectX 11 and 12: the edge of the model tree on the left can't be taken with the mouse any more. On step5 it could, slowly (a video of 2026-12-28). In which step it was lost isn't known.

splitter.exe has a border in six ways: drawn by the main window, a child window, a child window that clips the mouse, a pane with a sizing frame, a child window with a layered picture that is moved, and one next to a static control.

    x86_64-w64-mingw32-gcc -O2 -o splitter.exe splitter.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 splitter.py wine splitter.exe

**step5, step7 and step10 have all six right** (KWin 5.27.11, x86_64, 2026-12-29). So the problem isn't reproduced. Inventor does something that isn't in this program: graphics next to the border, panes of other threads or processes, or another way to find the border.
