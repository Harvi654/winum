# The frame of a window has its padding

Status: **trial**, not finished. Not in patches/series. In step3-edge.

In plain words: Windows makes the edge of a window from 1 point of border and 4 points of padding, and tells a program both numbers. Wine said that the padding is 0. AutoCAD draws its window itself and seems to leave just the padding free for the mouse. That was nothing.

## Why this one

[AutoCAD's calls](../../../docs/wine-repro/winewayland-window-edges/README.md#what-autocad-asks) while it calculates the frame of its restored window are three: IsZoomed(), SPI_GETNONCLIENTMETRICS and SM_CYCAPTION. On Windows it leaves 4, 0, 4, 4 free, in Wine 0, 0, 0, 0, also with a border of 5.
4 is what [Windows](../../../docs/wine-repro/windows-measure-frame-2026-12-27/README.md) has as iPaddedBorderWidth. **That AutoCAD takes this number is a conclusion**, until it was run.

## What it changes

- PaddedBorderWidth is 4 at 96 DPI if the registry has nothing else. **Every sizing frame in Wine becomes 8 wide instead of 4**, as on Windows. There 7 of them can't be seen, in Wine they can: windows whose frame Wine draws look thicker.
- A program made for Windows 6.1 or later gets border 1 and padding 4, SM_CXFRAME 4 and SM_CXPADDEDBORDER 4. An older one 5 and 0, 8 and 0.
- `BorderWidth=5`, which l4.sh set for AutoCAD, isn't needed. l4.sh doesn't set it for step3-edge.

## Measured in the container

- edge-drag.exe asked, a window that leaves the padding free: before, **none** of 8 edges and corners can be dragged (x86_64). With the patch 7 of 8 (x86_64 and i686), the upper edge has no padding there.
- edge-drag.exe standard 8 of 8, frame-switch.exe 20 of 20, child-order and hit-paths as before. x86_64.
- Widths of the frame as on Windows 10 in frame-state.exe, for 5.1 in 64 bits and 6.1 in 32 bits.

## Open

- **From which version on** isn't measured. 6.1 has the padding, 5.1 doesn't. 6.0 is counted as old, because Wine's test, built for 6.0, expects a padding of 0. [The package](../../../docs/wine-repro/windows-measure-border-2026-12-27/README.md) asks.
- user32/tests/sysparams.c, built for 5.2 and 6.0: one new line, SPI_GETBORDER is skipped by the test itself if there is padding, and that counts as a failure in Wine. **Built for 6.1: 6 new failures**, the padding and five sizes. The test calculates as for an older program there.
  What Windows has for these sizes is in the package too.
- user32/tests/win.c doesn't come to its end in the container, with or without the patch, it stops at the same line. No difference until there. L2 is still to be done.
- 32-bit programs were run with edge-drag.exe and frame-state.exe only.
- The structure without its last field, and the values for a DPI for an older program: the same package.
- On Windows a dialog with a caption and no sizing frame has the padding too, 8 instead of 3, if it was made for 6.1. Not changed here.
