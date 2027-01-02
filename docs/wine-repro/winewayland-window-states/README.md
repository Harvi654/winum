# What state a window has, step by step

[window-states.c](window-states.c) takes windows through 31 changes of their state, with two monitors 35, with `modes` 38. `quick` makes 60 times two to five random changes at once, and `taskbar` minimizes three windows that somebody has to bring back. After each it prints what the program wanted, what IsZoomed(), IsIconic() and IsWindowVisible() say, the sizes and the WM_SIZE messages. [window-states.py](window-states.py) runs it with Wine and adds from the log what the driver asked for, what the compositor answered, and what Wine keeps. The table for the patches is in [window-state-machine.md](../../compatibility/window-state-machine.md).

    x86_64-w64-mingw32-gcc -O2 -Wall -o window-states.exe window-states.c -lgdi32
    WAYLAND_DISPLAY=... python3 window-states.py wine window-states.exe [modes]

About 25 s. Without `modes` it is safe on Windows, [there is a package](../windows-measure-windows-2027-01-02/README.md). `modes` is only for Wine.

[run-desktop.sh](run-desktop.sh) does it on a real desktop, with a build that l4.sh has fetched and an empty prefix that it removes again. Run by the maintainer in Plasma with KWin 6.8.4, [see below](#a-real-plasma). **Hyprland isn't run.**

    bash run-desktop.sh WORK_DIRECTORY step36             the table
    bash run-desktop.sh WORK_DIRECTORY step36 taskbar     somebody has to click
    bash run-desktop.sh WORK_DIRECTORY step36 quick

A `!` is a state that the program didn't want, a `~` one where the compositor has another state than the window.

## Results, 2027-01-01, x86_64, no driver for graphics

**On Windows 10 and 11 all 31 steps end as the program wanted.** The steps that don't:

| | Wine 11.23 | step32 | step34 |
| --- | --- | --- | --- |
| KWin 5.27.11, nested, no panel, 38 steps | 5 | 5 | **0** |
| KWin 6.8.4, Plasma with a panel, 31 steps | not run | 5, with step31 | **0** |
| labwc 0.7.1, 38 steps | 4 | 4 | **0** |
| Weston 13, 38 steps | 2 | 2 | **0** |
| KWin with two monitors, 35 steps | not run, Wine puts both at one place | 5, [with this patch](../../../patches/candidates/win32u-one-mode-position/README.md) | **0** |
| sway, floating windows, 38 steps | 10, and one where the compositor has another state | 11 | 11 |
| sway with tiles, 31 steps | 7 | 7 | 7 |

The five faults were in Wine 11.23 too, so none came from our patches. i686 in Weston was the same as x86_64 with step33.

| Step | What happened | Corrected in step34 by |
| --- | --- | --- |
| 5 normal window minimized, 25 one of the size of the screen | it came back at once | [winewayland-minimized-stays](../../../patches/candidates/winewayland-minimized-stays/README.md) |
| 15 maximized and restored at once, 16 the other way round | the second change was lost | [winewayland-quick-state-changes](../../../patches/candidates/winewayland-quick-state-changes/README.md) |
| 20 a window without a sizing border is maximized | KWin refused | [winewayland-fixed-size-maximized](../../../patches/candidates/winewayland-fixed-size-maximized/README.md) |

With step34 in the nested KWin the **WM_SIZE messages are those of Windows in 30 of 31 steps**. In step 17, a new window that is shown maximized, there is one more.

What is left is sway, which refuses each request for maximized, [more about that](../../compatibility/window-state-machine.md#the-transitions). And steps 33 and 34, with `modes`: a window that was maximized in 800x600 keeps that size when the mode goes back to 1280x800. The same in Wine 11.23. What Windows does isn't measured.

## A real Plasma

The maintainer, 2027-01-01, KDE, kwin 6.8.4, 1920x1080 with a panel, step31: **steps 5, 15, 16, 20 and 25 wrong, the same five as in the nested KWin.** So it isn't because of the missing panel, as was thought here first. The work area is right, 1936x1056 for a maximized window above a panel of 40 points.

**With step34, the same evening: 31 of 31 right,** and the compositor has the state of the window in each. `taskbar` too, a click in the panel for a normal, a maximized and a fullscreen window: 9 of 9, each with its old state and size.

WM_SIZE is that of Windows in 29 of 31. In step 3, the first window that is maximized, and in step 17 there is one more. In step 3 Wine doesn't know of the panel before the first answer of the compositor, so the window has the size of the whole screen for a moment; without a panel, as in the nested KWin, there is only one. That is also why the test prints "work 1920x1080" at its start.

White windows that cover the panel are part of the test, steps 22, 24, 26, 28 and 30.

## What KWin sends after a window is minimized

    WAYLAND_DEBUG=1 wine window-states.exe 2>&1 | grep 'STEP\|xdg_toplevel'

One config with an empty list of states, so without "activated". If the user brings it back, one with it. Seen in KWin 5.27 and labwc. In sway the config after the request has "activated", because sway doesn't minimize.
