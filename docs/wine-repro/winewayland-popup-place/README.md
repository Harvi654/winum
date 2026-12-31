# Where a menu and the small window below it end up

AutoCAD 2027 on step10, 2026-12-29: the menus of the status bar (scale, workspace) open near the middle of the screen, not at their button. The maintainer's pictures from Windows show them at the button. Their lower ends are at the same height, about 518 of 1080, whatever their size.

popup-place.exe opens a popup (100x300, has to be at 1000,440) in twenty ways, a to i first, in four of them with a small anchor window below it (20x20, at 1000,740). popup-place.py finds both on the screen by their colour.

    x86_64-w64-mingw32-gcc -O2 -o popup-place.exe popup-place.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 popup-place.py wine popup-place.exe

## Results, 2026-12-29, 1280x800, KWin 5.27.11

step5 and step10 are the same, x86_64. The first four cases also with i686 and step10.

| | Case | Popup | Anchor |
| --- | --- | --- | --- |
| a | the anchor has no owner, is shown without being activated, and owns the popup | right | right |
| **b** | **the same, but the anchor is activated** | **630,90** | **630,390, the middle of the screen** |
| c | the anchor is owned by the main window | right | right |
| **d** | the anchor has no owner and is never shown | **not on the screen** | - |
| **e** | no owner, activated when shown | **590,250, the middle** | - |
| f | no owner, not activated | right | - |
| g | as f, 1x1 at 0,0 first, moved later | right | - |
| **h** | no owner, not activated, begins above the screen (y -50) | **590,250** | - |
| i | as f, activated later | right | - |

Weston: the same cases are wrong, only the places differ.

## Why

**Source, Wine 11.23:** is_window_managed() says yes for every window that is activated when it is shown. Then it is an xdg_toplevel, and the compositor chooses its place. The popup is a part of the anchor, so it keeps its distance to it and moves along. In case h win32u looks for a window below the left upper corner, there is none, and the popup becomes a window of its own. The rule is in Wine without our patches; there it was read, not run.

**AutoCAD does it, traced by the maintainer on step10, 2026-12-29**, with `L4_TRACE=windows` and place-report.py. For every opening of the two menus, three times each:

| | Window 1x1 | Menu |
| --- | --- | --- |
| scale | 1706,1012 | 141x614 at 1706,398 |
| workspace | 1771,1012 | 194x178 at 1726,834 |

AutoCAD asks for the right places, both menus end at the 1x1 window at the button. The compositor puts the 1x1 window, a window of its own, in the middle of the screen, and the menu goes along.

**Differs from case b:** the style of the 1x1 window is 0x16080000: visible, WS_SYSMENU, neither WS_POPUP nor WS_CAPTION, and its last flags contain SWP_NOACTIVATE. So "activated" may not be the reason that it is managed, is_window_managed() has others, such as owning a popup **[?]**. A case with exactly this style is missing.

## Not run

Windows. popup-place.c itself wasn't run there, only the menus of AutoCAD were compared.

## With the style of AutoCAD's window, 2026-12-29

Six more cases, step11-trace, KWin 5.27.11. The anchor has the style 0x16080000, WS_VISIBLE | WS_SYSMENU without WS_POPUP. Its caption is taken away after it was created, as CreateWindow() adds one. The reason is what the driver wrote for the anchor.

| | Case | Anchor, has to be at 1000,740 | Reason |
| --- | --- | --- | --- |
| **j** | no owner, 1x1, shown with activation | **639,399** | ACTIVATED, later ACTIVE |
| k | as j, shown without activation | right | none |
| **l** | no owner, created visible | **576,379, and 127x42** | ACTIVATED, later ACTIVE |
| **m** | as l, then the main window is activated | **576,379, and 127x42** | the same |
| n | as l, owned by the main window | right | none |
| o | as k, and the popup is topmost and a tool window | right | none |

**AutoCAD's own reason, step11-trace, 2026-12-29:** ACTIVE, and `owner=yes`, but no visible owner. None of the cases above has that.

## An owner that is never shown

Cases p to t. The owner is a window that was never shown. KWin 5.27.11, x86_64 and with the patch also i686:

| | Case | step12 | with [winewayland-hidden-owner](../../../patches/candidates/winewayland-hidden-owner/README.md) |
| --- | --- | --- | --- |
| p | the anchor has AutoCAD's style, 1x1, activated | **639,399** | right |
| q | 20x20, not activated | **neither is on the screen** | right |
| r | activated at 300,300, then both are moved | **630,390** | right |
| s | the window below is hidden. The anchor has to stay, the place is up to the compositor | stays | stays |
| t | and it is shown again | the anchor is behind it | the same |

d, a popup whose owner is never shown, is right with the patch too. All others are the same.

## A WPF program

wpf-menu opens a window of 1x1 without a frame, transparent, ShowInTaskbar=false, with a popup on it. It has the style 0x16080000, ex_style 0x00080000, a hidden owner and at the end the flags 0x1837, all as AutoCAD's.

    dotnet publish -c Release -r win-x64 --self-contained true -o out
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 popup-place.py wine out/wpfmenu.exe

| | step11-trace | with the patch |
| --- | --- | --- |
| w, activated | popup 639,99, small window 639,399 | 1000,440 and 1000,740, right |
| x, not activated | popup right, small window not shown | both right |

## The window below changes, 2026-12-30

R118 to R120 of the [review of step15](../../compatibility/review-step15.md). The owner is never shown in all of them. The program prints how often a window was asked with WM_NCHITTEST about the point beside the corner. KWin 5.27.11, x86_64, step16 also in Weston, i686.

| | Case | step15 | [version 2](../../../patches/candidates/winewayland-hidden-owner-v2/README.md), in step16 |
| --- | --- | --- | --- |
| **u** | a window with a caption | **placed as a part of the window below** | the compositor places it, as before step13 |
| **v** | the program hides the anchor when it is asked about the point | **the anchor isn't on the screen** | right, nobody asks |
| w | the window below becomes a part of another one | right | right |
| x | the window below is hidden, there is another one below that | right | right |
| y | a window that lets the mouse through is above | right | right |
| **z** | the window below goes with its thread | **the anchor is gone** | stays |

step15 asks once in u to y, step16 never.

## A window between, 2026-12-31

R125 of the [review of step16](../../compatibility/review-step16.md). As q, with another window between main and the anchor that covers the point beside its corner. `popup-place.exe A D`. KWin 5.27.11 and Weston, step20 x86_64, the patch also i686:

| | The window between | step20 | with [winewayland-undrawn-below](../../../patches/candidates/winewayland-undrawn-below/README.md) |
| --- | --- | --- | --- |
| **A** | layered, and never drawn | **neither the popup nor the anchor is on the screen** | right |
| B | has an empty region | right | right |
| C | layered, fully transparent | right | right |
| D | can be seen, owned by main | right | right |

Vanilla Wine 11.23 shows neither of the two in any of the four (Weston).

## The window below changes all the time, 2026-12-31

R126. The window below is chosen, the lock is given back, and only then it is used. below-storm.exe hides, shows and destroys the window below in another thread, makes it a part of main and sets it free, while the small window is made, shown and moved. Afterwards the small window has to be at its place.

    python3 popup-place.py wine below-storm.exe [SECONDS [ROUNDS]]

step21, with a wait of 20 ms built into the driver between the two: right in 30 of 30 rounds (Weston x86_64 and i686, KWin i686), without the wait in 9 of 9 (Weston, i686). One more round wasn't valid: an earlier version of the test had just destroyed the small window. No crash, no protocol error that ended the program. **So the fault wasn't found.** After the wait the driver asks for the window again and takes the surface that it has then.
