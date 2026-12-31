# The text input and a window don't wait for each other

Status: **trial**, waits for review. Not in patches/series. In step12. Answers R93 of the [review of step10](../../../docs/compatibility/review-step10.md).

In plain words: one thread moved the text cursor, another one changed a window. Each held a lock that the other needed, and the program stood still.

## The problem

WAYLAND_SetIMECompositionRect() locked the text input, then the data of the window. wayland_surface_destroy() is called with the data of the windows locked and locks the text input. **Measured** on step10: a hang in each run, without any help for the fault. The order is the same in Wine 11.23 without patches, read, not run.

No hang in a CAD program is known to come from this.

## The fix

The focus is looked at, the text input is let go, the rectangle is calculated with the window locked, and the focus is looked at again before it is sent.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step12 applies to Wine 11.23 with --fuzz=0, the changed DLL builds here. The build is step12 |
| L2 | with the other corrections of step12, KWin and Weston in Xvfb: see [the review](../../../docs/compatibility/review-step10.md#nothing-else-broke). The tests of Wine weren't run |
| L3 | [lock-stress](../../../docs/wine-repro/winewayland-lock-stress/README.md) `ime`: step10 hangs after 186 to 2326 rounds, corrected 101679 rounds and no hang. A focus that changes in between is only read |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- An input method such as fcitx wasn't used, only the text input of KWin.
