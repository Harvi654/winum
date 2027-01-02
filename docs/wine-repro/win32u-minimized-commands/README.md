# What does a command make of a minimized window?

[minimized-commands.c](minimized-commands.c) is a **MEASURE** program, it judges nothing. A window is normal or maximized, then minimized, perhaps hidden, and gets one of 14 commands: ShowWindow() with seven values, SC_RESTORE and SC_MAXIMIZE, and five calls of SetWindowPlacement(). Three kinds of windows, 168 cases. Printed are the state and the placement before and after, the messages, and the state after it is minimized and restored once more.

    x86_64-w64-mingw32-gcc -O2 -Wall -static -o minimized-commands.exe minimized-commands.c -lgdi32

40 seconds, safe on Windows: no clicks, no change of the resolution. Artifact `measure-minimized` of "Build Windows measurement package", with [run-measure.bat](run-measure.bat), two minutes for both architectures.

Two more programs are for R184 of the [review of step35](../../compatibility/review-step35.md): [minimized-refused.c](minimized-refused.c), [below](#a-command-is-refused-r184), and [placement-commands.c](placement-commands.c), all twelve commands of SetWindowPlacement() for a window that is normal or maximized, minimized or not, 96 cases. The second one is in the package [l1-minimized2](../windows-l1-minimized2-2027-01-02/README.md), [its results](#all-commands-of-setwindowplacement).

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

Windows 10 (19045.6466) and Windows 11 (26300.10251), x86_64 and i686, 2027-01-01: **all four runs are the same to the last line,** with the messages. [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt). Overlapped windows, popups and children are the same, hidden or not.

A window that was normal before: no difference to Wine. One that was maximized, and then minimized:

| | becomes | WPF_RESTORETOMAXIMIZED afterwards | minimized and restored once more | Wine 11.23 |
| --- | --- | --- | --- | --- |
| SW_SHOWNORMAL, SW_SHOWDEFAULT | **normal** | yes | normal | maximized |
| SW_SHOWNOACTIVATE | **maximized** | yes | maximized | normal |
| SW_RESTORE, SC_RESTORE, SW_MAXIMIZE, SC_MAXIMIZE | maximized | yes | maximized | the same |
| SW_SHOW, SW_SHOWNA | stays minimized | yes | maximized | the same |
| SetWindowPlacement(), SW_SHOWNORMAL or SW_RESTORE, flags 0 or WPF_RESTORETOMAXIMIZED | **normal** | **no** | normal | maximized |
| SetWindowPlacement(), SW_SHOW, WPF_RESTORETOMAXIMIZED | stays minimized | yes | maximized | the same |

A CBT hook gets SW_SHOWNORMAL for SW_SHOWDEFAULT. Wine passes SW_SHOWDEFAULT. Not corrected.

With [win32u-minimized-commands](../../../patches/candidates/win32u-minimized-commands/README.md) the states and placements are those of Windows in all 168 cases, KWin 5.27. The messages still differ in details.

## A command is refused (R184)

[minimized-refused.c](minimized-refused.c): the window refuses WM_QUERYOPEN, or a CBT hook refuses HCBT_MINMAX, or nobody refuses. Then it is restored without a refusal. What does it still know? 15 commands, 90 cases, 25 seconds. Artifact `measure-refused`, [run-refused.bat](run-refused.bat).

Windows 10 (19045.6466) and Windows 11 (26300.10251), x86_64 and i686, 2027-01-02: **all four runs are the same to the last line.** [Windows 10](result-refused10.txt), [Windows 11](result-refused11.txt).

- **ShowWindow()** that is refused changes nothing. A window that was maximized comes back maximized.
- **SetWindowPlacement()** takes the normal rectangle and the flags also if it is refused. Afterwards WPF_RESTORETOMAXIMIZED is what the call had, whatever the window was before. So flags 0 make it forget that it was maximized, and WPF_RESTORETOMAXIMIZED makes a window maximized later that never was.
- If it isn't refused, SW_SHOWNORMAL, SW_RESTORE and SW_SHOWNOACTIVATE give a normal window, with either flags. ShowWindow( SW_SHOWNOACTIVATE ) brings the maximized one back, the two aren't alike.
- It makes no difference who refuses. SetWindowPlacement() returns TRUE in any case.

| KWin 5.27, x86_64 | other than Windows, of 90 |
| --- | --- |
| step36 (the same code as step35 here) | 9: SW_SHOWNOACTIVATE, SW_SHOWMINIMIZED, and SW_MAXIMIZE that is refused |
| with [win32u-minimized-commands-v2](../../../patches/candidates/win32u-minimized-commands-v2/README.md) | **0** |
| Wine 11.23 | not to be judged, the minimized window comes back by itself there |

Under X11 (Xvfb, openbox) Wine 11.23 differs in 26 cases. Some of them are only about the place of a normal window, there the window manager has a part in it.

## All commands of SetWindowPlacement()

[placement-commands.c](placement-commands.c), Windows 10 and 11, x86_64 and i686, 2027-01-02, the same in all four runs. The results are [with those of the test](../windows-l1-minimized2-2027-01-02/README.md#results-2027-01-02). Compared with step36 and win32u-minimized-commands-v2, KWin 5.27, x86_64:

- **A minimized window, 48 cases: no difference.** The rule that only the flags of the call count is right for all twelve commands.
- **A window that isn't minimized, 48 cases: four come to another state.** The patch doesn't touch them, and the lines of Wine that do it are the same in 11.23 (source). **Not corrected,** the cases are rare and no program is known that needs them:

| | Windows | Wine |
| --- | --- | --- |
| maximized, then SW_SHOWMINIMIZED, SW_MINIMIZE or SW_SHOWMINNOACTIVE with flags 0 | forgets that it was maximized, comes back **normal** | comes back maximized |
| normal, then SW_FORCEMINIMIZE with WPF_RESTORETOMAXIMIZED | the flag isn't taken, comes back **normal** | comes back maximized |

- GetWindowPlacement() says WPF_RESTORETOMAXIMIZED for a window that is maximized now, and Wine doesn't if it never was minimized. Wine's own tests know that, it is a todo_wine in win.c.
