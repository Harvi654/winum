# A window that is owned by its own child

Status: **trial**, waits for review. Not in patches/series. In step16, new. Found with Wine's own test of user32, not in the review. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: a program can make a circle of windows that own each other, and Wine looked for the end of it forever: the program hung with one processor busy.

## The problem

**Measured,** 2026-12-30: `user32_test win` never ends on step10 and step16 before this patch, vanilla Wine 11.23 does. The stack has get_visible_owner() below WAYLAND_WindowPosChanged(). It came with our patch [winewayland-nearest-visible-owner](../winewayland-nearest-visible-owner/README.md), so all combined builds have it.

[child-owner](../../../docs/wine-repro/winewayland-dialog-owner/README.md) shows it with few lines: a window that isn't shown gets its own child as its owner. **Windows 11 accepts the owner as well, and hangs as a whole** when the window is moved and shown, 2026-12-30. So there is nothing to copy, the patch only keeps Wine from hanging. Wine accepts it.

## The fix

One function goes to the next owner. It remembers one window and moves on to a later one after 1, 2, 4, 8... steps. In a circle that window is met again, however long the way to the circle is. The window that was asked about is never its own owner.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | `user32_test win`: see the [review](../../../docs/compatibility/review-step15.md) |
| L3 | child-owner, 5 cases: all end. Before, case 1 hangs. KWin 5.27.11, x86_64 |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- No CAD program is known to do it, and none that works on Windows can.
