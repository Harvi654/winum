# Two monitors at the same place

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step33, not in patches/series.

In plain words: with two screens side by side Wine told the programs that both lie at the same place. So for a program there was only one place, and a window could not be put on the second screen.

## The problem

Found 2027-01-01, when [window-states](../../../docs/wine-repro/winewayland-window-states/README.md) and [popup-target](../../../docs/wine-repro/winewayland-popup-target/README.md) were run with two monitors. In nested KWin 5.27.11 and Weston 13 with two outputs, Wine 11.23 and step32 report

    MON 0,0 640,600
    MON 0,0 640,600

The compositor says 0,0 and 640,0, and winewayland passes that on rightly (`trace+system`: "current 640x600 ... at (640,0), host_modes_count 1").

add_modes() in win32u/sysparams.c gets two things: the current mode, with the position, and the list of the modes that the host has, without one. If that list has one entry only, it is taken as the physical mode, and the current mode is made from it. The position is lost there.

A compositor may tell only the mode that is in use, as the two did here. **[?]** Whether real screens in KDE Plasma 6 and Hyprland give one mode or more: nobody has looked yet. It is easy to see, with two monitors `window-states.exe` prints the steps "to the other monitor".

## The fix

The physical mode gets the position of the current one. Two lines.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | not run by the maintainer. Wine's own test wants it: see L2 |
| L2 | KWin 5.27, x86_64. **user32 sysparams: 19 failures before, 10 after.** The nine that are gone say "Expect dmFields to contain DM_POSITION", with one monitor. user32 monitor with one monitor: the same. With two: 81 before, 88 after, twice each, see below |
| L3 | two monitors in KWin and Weston: 0,0 and 640,0. A window is moved to the other one, maximized there and restored, and a popup opens there at its place |
| L4 | waits. The maintainer has one monitor, nothing changes for him |

**user32 monitor with two monitors.** Seven failures are gone (line 3609, both monitors were the primary one). 14 are new, and Wine 11.23 never got to them, as they need two monitors at two places:

- Lines 3808 to 3883, twelve: a child window that becomes a top-level window on another monitor should get WM_DPICHANGED. Wine doesn't send it. Not looked at any further.
- Lines 3020 and 3027: the bitmap of the screen should be a new one after the mode has changed. get_display_bitmap() makes a new one only if the rectangle around all monitors changes, and it doesn't if the first monitor becomes smaller and the second stays (source).

## Open

If monitors are moved while programs run, the position may come from the registry, where the old one is stored **[?]**. Read, not measured.

<!-- winum-test: l3-only: needs two monitors whose host tells one mode only, which isn't so on Windows; Wine's sysparams test covers the field -->
