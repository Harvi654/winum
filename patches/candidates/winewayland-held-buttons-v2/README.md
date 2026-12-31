# Which mouse buttons are held, version 2

Status: **trial**, waits for review. Not in patches/series. In step16. Replaces [winewayland-held-buttons](../winewayland-held-buttons/README.md), answers R121. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: after a window was dragged at its edge, Wine could still think that the mouse button is held.

## The problem

Found by Codex in the source: the program was told that the button is released, but the bit and the serial of it stayed until the pointer entered a window again. **Not reproduced:** the compositors that we have, KWin 5.27.11 and Weston, let the pointer enter again after each resize.

## The fix

The bit of this button and its serial are cleared, those of other buttons not.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | the tests of Wine weren't run |
| L3 | edge-drag 8 of 8 (x86_64 and i686), drag-release 4 of 4, on-screen 9 of 9, drag-out and splitter right. A test that fails without version 2 is missing |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- With two buttons held, the release of one still sets button_serial to 0, as before.
