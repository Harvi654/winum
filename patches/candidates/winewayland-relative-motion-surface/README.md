# A mouse motion for a window that has just lost its surface

Status: **trial**, waits for review. Not in patches/series. In step12. Answers R95 of the [review of step10](../../../docs/compatibility/review-step10.md).

In plain words: with a mouse that is held by a program, a motion could arrive just when the window went away, and the whole program ended.

## The problem

relative_pointer_v1_relative_motion() looks the window up, then locks it, and used its surface without asking whether it is still there. **Measured only with help:** nested KWin sends no relative motion here, so the test build calls the function with each ordinary motion and waits 2 ms at the place in question. With that step10 reads address 0x100 and the program ends.

## The fix

If the surface is gone, the motion is ignored, as wayland_pointer_motion does it already.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step12 applies to Wine 11.23 with --fuzz=0, the changed DLL builds here. The build is step12 |
| L2 | with the other corrections of step12, KWin and Weston in Xvfb: see [the review](../../../docs/compatibility/review-step10.md#nothing-else-broke). The tests of Wine weren't run |
| L3 | [lock-stress](../../../docs/wine-repro/winewayland-lock-stress/README.md) `pointer`, with the same help in both: step10 ends, corrected 351 rounds |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- Not seen with a real relative motion.
