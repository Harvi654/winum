# The frame of a window has its padding

Status: **trial**, not finished. Not in patches/series. In step3-edge to step6. Reviewed on 2026-12-28 (R81, R90). **It was the right number (2026-12-28):** the right and the lower edge of AutoCAD can be dragged now. The three that can't have [another reason](../winewayland-window-on-screen/README.md).

In plain words: Windows makes the edge of a window from 1 point of border and 4 points of padding, and tells a program both numbers. Wine said that the padding is 0. AutoCAD draws its window itself and seems to leave just the padding free for the mouse. That was nothing.

## Why this one

[AutoCAD's calls](../../../docs/wine-repro/winewayland-window-edges/README.md#what-autocad-asks) while it calculates the frame of its restored window are three: IsZoomed(), SPI_GETNONCLIENTMETRICS and SM_CYCAPTION. On Windows it leaves 4, 0, 4, 4 free, in Wine 0, 0, 0, 0, also with a border of 5.
4 is what [Windows](../../../docs/wine-repro/windows-measure-frame-2026-12-27/README.md) has as iPaddedBorderWidth. That AutoCAD takes this number was a conclusion, the run of step3-edge confirms it.

## What it changes

- PaddedBorderWidth is 4 at 96 DPI if the registry has nothing else. **Every sizing frame in Wine becomes 8 wide instead of 4**, as on Windows. There 7 of them can't be seen, in Wine they can: windows whose frame Wine draws look thicker.
- A program made for Windows 6.0 or later gets border 1 and padding 4, SM_CXFRAME 4 and SM_CXPADDEDBORDER 4. An older one 5 and 0, 8 and 0. SystemParametersInfoForDpi() and GetSystemMetricsForDpi() give 1, 4, 4 and 4 to both.
- `BorderWidth=5`, which l4.sh set for AutoCAD, isn't needed. l4.sh doesn't set it for step3-edge and step4.

## Measured in the container

- edge-drag.exe asked, a window that leaves the padding free: before, **none** of 8 edges and corners can be dragged (x86_64). With the patch 7 of 8 (x86_64 and i686), the upper edge has no padding there.
- edge-drag.exe standard 8 of 8, frame-switch.exe 20 of 20, child-order and hit-paths as before. x86_64.
- [The same on Windows 10 and 11](../../../docs/wine-repro/windows-measure-border-2026-12-27/README.md) and here in frame-state.exe, for 5.2 and 6.0, x86_64 and i686: everything that the patch changes, SM_CXFULLSCREEN, SM_CXMAXTRACK and SM_CYMAXTRACK included.

v1 took 6.1 as the beginning. Its build of step3-edge, from a84e3f7, was stopped.

## Open

- **Setting the numbers is wrong in three ways** (R81), [measured on Windows](../../../docs/wine-repro/windows-measure-metrics-2026-12-28/README.md#what-windows-says-2026-12-28) on 2026-12-28:
  - short size, ANSI: the padding becomes 0. Windows takes the number for border and padding together (2 from 5/7 gives 1/1).
  - short size, Unicode: the padding stays 7. The same on Windows as ANSI.
  - full size, a program for 5.2: the padding stays. Windows takes both numbers as they are.

  v2 waits for [the second package](../../../docs/wine-repro/windows-measure-short-2026-12-28/README.md), as two rules fit the short size.
- [The six failures, one by one](../../../docs/compatibility/review-step5.md#r90-one-by-one).
- **user32/tests/sysparams.c, built for 6.0, has 6 new failures: the padding and five sizes.** Windows has what the patch gives for the padding, SM_CXFULLSCREEN and the two of MAXTRACK, SM_CYMIN is the caption and 16 there as here. So the test has to change, not the patch. Not done yet.
  Built for 5.2: one new line, the test skips SPI_GETBORDER itself if there is padding, and that counts as a failure in Wine.
- SM_CXMIN is 136 on Windows, 127 here, 119 before. The frames in it are right now. The rest is the caption: a button is 36 wide there and 18 here, the caption 23 and 26 here, with or without the patch.
- user32/tests/win.c doesn't come to its end in the container, with or without the patch, it stops at the same line. No difference until there. L2 is still to be done.
- 32-bit programs were run with edge-drag.exe and frame-state.exe only.
- On Windows a window with a caption and no sizing frame has the frame of a sizing one, 8 instead of 3, if there is a padding and the program was made for 6.0 or later. Not changed here.
