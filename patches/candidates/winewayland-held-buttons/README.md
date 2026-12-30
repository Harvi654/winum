# Which mouse buttons are held

**Replaced on 2026-12-30 by [winewayland-held-buttons-v2](../winewayland-held-buttons-v2/README.md).** This one stays as it was reviewed.

Status: **trial**, waits for review and for L4. Not in patches/series. In step12. Answers R101 of the [review of step10](../../../docs/compatibility/review-step10.md).

In plain words: a window isn't moved while a mouse button is held. With two buttons held and one released, Wine thought that none was.

## The problem

[winewayland-window-on-screen-v2](../winewayland-window-on-screen-v2/README.md) asked button_serial, which any release sets to 0. **Measured** on step10: with the left button held and the right one pressed and released, the window was moved.

## The fix

A bit for each button. All are cleared when the pointer enters, as before.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step12 applies to Wine 11.23 with --fuzz=0, the changed DLL builds here. The build is step12 |
| L2 | with the other corrections of step12, KWin and Weston in Xvfb: see [the review](../../../docs/compatibility/review-step10.md#nothing-else-broke). The tests of Wine weren't run |
| L3 | [on-screen](../../../docs/wine-repro/winewayland-window-edges/README.md), ninth case: step10 8 of 9, corrected 9 of 9, x86_64 and i686 |
| L4 | not run |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- button_serial itself is as before. It is used to start a move or a resize.
