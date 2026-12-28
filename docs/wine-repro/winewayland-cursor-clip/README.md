# How far the mouse gets with a clip rectangle

For [winewayland-cursor-clip](../../../patches/candidates/winewayland-cursor-clip/README.md). Reported on 2026-12-28 with step7 in Inventor: with the menu of the right mouse button open the mouse sticks to the parts
of the menu, on Windows it moves freely.

| File | |
| --- | --- |
| cursor-clip.c | 24 cases: no popup, a solid one, a layered one with only 60x60 drawn, the same in the size of the screen, a dialog with a caption; each with several rectangles for ClipCursor(). Asks GetCursorPos() at five points |
| cursor-clip.py | moves the mouse in the X server that the compositor runs in, one pixel at a time |
| clip-stress.c | changes the shape of a window and the clip rectangle in two threads, for the locks |
| run-measure.bat | for Windows. There the program moves the mouse itself |

    x86_64-w64-mingw32-gcc -O2 -o cursor-clip64.exe cursor-clip.c -lgdi32
    Xvfb :50 -screen 0 1280x800x24 &
    kwin_wayland --x11-display :50 --width 1280 --height 800 --socket wl-test --no-lockscreen &
    export WAYLAND_DISPLAY=wl-test
    DISPLAY=:50 python3 cursor-clip.py wine cursor-clip64.exe external        or "external 9 16" for some of the cases

## Results, 2026-12-28

**KWin 5.27.11** (Ubuntu 24.04), nested in Xvfb, drawing without a GPU. Numbers are pixels from the middle of the main window, in brackets what it should be.

| Case | step7 | with the patch |
| --- | --- | --- |
| 16 to 19, layered in the size of the screen, all rectangles | stops at 29,29 and -30,-30, the edge of what is drawn (150,130 and -200,-150) | right |
| 21, 22, dialog, clipped to the main window or a part of it | stops at 99,99 and -100,-100, the edge of the dialog | right |
| the other 18 | right | right |
| all | 18 of 24 | **24 of 24, x86_64 and i686** |

In 16 the program doesn't call ClipCursor() at all. Wine does it by itself for a foreground window of the size of the monitor.

- Weston 13 can't be used for 16 to 19: it puts a black surface behind a fullscreen window, which takes the mouse. The edge at what is drawn is there too with step7.
- Popups without a caption are subsurfaces, neither compositor holds the mouse in these. So 5 and 11 are right in step7 already.
- KWin drops a step of the mouse that would leave the area, it doesn't shorten it. With steps of 12 pixels the mouse stops up to 11 pixels before the edge. Not ours.
- clip-stress.exe, 20 seconds: about 2000 changes of the shape and 2100 of the rectangle, no hang, in KWin and in Weston.

**Windows 10 (19045) and 11 (26300), 2026-12-28:** 24 of 24, x86_64 and i686, the same numbers on both: [result-windows10.txt](result-windows10.txt), [result-windows11.txt](result-windows11.txt).
So the mouse gets everywhere in the rectangle, whichever window is in the foreground and whatever its shape is, and a foreground window of the size of the screen limits nothing (16).
There the program moves the mouse with SendInput().

A newer KWin than 5.27 is what the maintainer has. The L4 test is for that.
