# A window whose owner is never shown, version 3

Status: **trial**, waits for the review of the whole series. Not in patches/series. In the [consolidated build](../consolidated/README.md).

[Version 2](../winewayland-hidden-owner-v2/README.md) and [winewayland-undrawn-below](../winewayland-undrawn-below/README.md) in one patch, the second one corrects the search of the first. Their pages have the problem and how it was found. **The code is the same as with the two,** compared file by file.

In plain words: some menus belong to a window that nobody ever sees. The desktop then didn't know where to put them. Now they are put on the window that lies below their corner, and one that was never drawn doesn't count.

## Validation

| Level | |
| --- | --- |
| L0 | the whole consolidated series applies to Wine 11.23 with --fuzz=0 |
| L2 | the driver has no tests |
| L3 | [popup-place](../../../docs/wine-repro/winewayland-popup-place/README.md) p to z and A to D right in KWin 5.27.11 and Weston, dialog-owner 13 of 13, owner-circle 5 of 5 |
| L4 | as a part of step24, whose code is the same: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer) |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

As on the page of version 2.
