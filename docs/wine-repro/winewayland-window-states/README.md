# What state a window has, step by step

[window-states.c](window-states.c) takes windows through 31 changes of their state, with two monitors 35, with `modes` 38. After each it prints what the program wanted, what IsZoomed(), IsIconic() and IsWindowVisible() say, the sizes and the WM_SIZE messages. [window-states.py](window-states.py) runs it with Wine and adds from the log what the driver asked for, what the compositor answered, and what Wine keeps. The table for the patches is in [window-state-machine.md](../../compatibility/window-state-machine.md).

    x86_64-w64-mingw32-gcc -O2 -Wall -o window-states.exe window-states.c -lgdi32
    WAYLAND_DISPLAY=... python3 window-states.py wine window-states.exe [modes]

About 25 s. Without `modes` it is safe on Windows, [there is a package](../windows-measure-windows-2027-01-02/README.md). `modes` is only for Wine.

[run-desktop.sh](run-desktop.sh) does it on a real desktop, with a build that l4.sh has fetched and an empty prefix that it removes again. It was only tried in nested KWin yet, **no run on a real Plasma 6 or Hyprland.**

    bash run-desktop.sh WORK_DIRECTORY step31

A `!` is a state that the program didn't want, a `~` one where the compositor has another state than the window.

## Results, 2027-01-01, x86_64, 38 steps, no driver for graphics

| | Wine 11.23 | step32 |
| --- | --- | --- |
| Weston 13 | 2 not as wanted | 2 |
| KWin 5.27.11, nested, no panel | 5 | 5 |
| labwc 0.7.1 | 4 | 4 |
| sway, floating windows | 10, and one where the compositor has another state | 11 |
| sway with tiles, 31 steps | 7 | 7 |
| KWin with two monitors, 35 steps | not run, Wine puts both at one place | 5, [with this patch](../../../patches/candidates/win32u-one-mode-position/README.md) |
| Weston with two monitors, 35 steps | the same | 2, with it |

**The same steps in both,** so none of them comes from our patches. The one more in sway is step 16, where Wine 11.23 ends with a maximized window that the compositor has in fullscreen. i686 in Weston is the same as x86_64. sway refuses each request for maximized, [more about that](../../compatibility/window-state-machine.md#the-transitions).

| Step | What happens | Where |
| --- | --- | --- |
| 5 normal window minimized | it comes back at once | KWin, labwc |
| 25 window of the size of the screen minimized | the same | KWin, labwc |
| 15 maximized and restored at once | **it stays maximized** | all three |
| 16 restored and maximized at once, twice | **it stays normal** | all three |
| 20 a window without a sizing border is maximized | refused. Wine leaves it as large as the screen, but not maximized | KWin |

Step32 differs from Wine 11.23 where it should: a maximized window begins at -8,-8 as on Windows and not at -4,-4, a restored one has its old place also in step 15, and a window with a caption isn't made fullscreen because it is as large as the monitor (step 30).

## Why

Steps 5 and 25: after `set_minimized` the compositor sends one more configure, because the window isn't the active one any more. The driver takes each configure of a minimized window for the wish to show it again. The protocol tells the two apart only by the state "activated", which the driver doesn't look at. KWin without a panel can't show a minimized window anywhere **[?]**, so a real Plasma may behave in another way. The maintainer never reported it there.

Steps 15 and 16: the first request is on its way, and the compositor hasn't answered. The second one compares with the last answer, finds nothing to do, and sends nothing. Then the answer to the first one comes. This is "quick state changes" of the list of open problems, now with a test.

Step 20: the limits of the size are taken back right before the request, but count from the next commit on. [winewayland-maximized-size-limits](../../../patches/candidates/winewayland-maximized-size-limits/README.md) has the same cause for the way back.

Steps 33 and 34, with `modes`: a window that was maximized in 800x600 keeps that size when the mode goes back to 1280x800. The same in Wine 11.23. What Windows does isn't measured.

None of these is corrected yet.
