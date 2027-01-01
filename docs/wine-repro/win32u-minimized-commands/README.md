# What does a command make of a minimized window?

[minimized-commands.c](minimized-commands.c) is a **MEASURE** program, it judges nothing. A window is normal or maximized, then minimized, perhaps hidden, and gets one of 14 commands: ShowWindow() with seven values, SC_RESTORE and SC_MAXIMIZE, and five calls of SetWindowPlacement(). Three kinds of windows, 168 cases. Printed are the state and the placement before and after, the messages, and the state after it is minimized and restored once more.

    x86_64-w64-mingw32-gcc -O2 -Wall -static -o minimized-commands.exe minimized-commands.c -lgdi32

40 seconds, safe on Windows: no clicks, no change of the resolution. Artifact `measure-minimized` of "Build Windows measurement package", with [run-measure.bat](run-measure.bat), two minutes for both architectures.

## Why

Windows 10 and 11, both architectures, 2027-01-01, [the last line of window-states quick](../windows-measure-windows-2027-01-02/README.md#results-of-the-second-version): a window is maximized, minimized, and then ShowWindow(SW_SHOWNORMAL) is called. **Windows makes a normal window of it, Wine a maximized one.**

The reason in Wine (source): window_min_maximize() in win32u/window.c handles SW_SHOWNORMAL, SW_RESTORE and SW_SHOWDEFAULT alike. For a minimized window it looks at WIN_RESTORE_MAX, and makes it maximized again if that is set. For SW_RESTORE that is right. Only SW_SHOWNOACTIVATE takes the flag away before.

## Wine, 2027-01-01

| | SW_SHOWNORMAL of such a window |
| --- | --- |
| **Windows 10 and 11** | **normal** |
| Wine 11.23 with winex11 | maximized |
| step33 in KWin 5.27 | normal, **but for the wrong reason** |
| step34 in KWin 5.27 | maximized |

- In step33 the minimized window came back by itself, [the fault that step34 corrects](../../../patches/candidates/winewayland-minimized-stays/README.md). So it wasn't minimized any more when the command came. That hid this fault.
- **Step34 in KWin has the same states and placements as Wine 11.23 with winex11 in all 168 cases.** Step33 differs in 62.
- In window-states quick, which waits for half a second in between, Wine 11.23 with winex11 gives a normal window too. There the window manager (openbox) may have a part in it **[?]**, not looked at.

## Windows

**Not run yet.** Only the one case above is known. What the other commands do, with SetWindowPlacement() and for children, and whether Windows still knows afterwards that the window was maximized, has to be measured before anything is corrected.
