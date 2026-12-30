# A transparent window drawn from another window

**Replaced on 2026-12-30 by [win32u-layered-source-dc-v2](../win32u-layered-source-dc-v2/README.md).** This one stays as it was reviewed.

Status: **trial**, waits for review and for L4. Not in patches/series. In step12. Answers R94 and R102 of the [review of step10](../../../docs/compatibility/review-step10.md).

In plain words: a program can take the picture for a transparent window from another window. Then two locks could be taken in the wrong order, and the program stood still.

## The problem

UpdateLayeredWindow() draws with the surface of the window locked. If the source is the DC of a window, NtGdiAlphaBlend() can bring that DC up to date first, for which it takes the user lock. Another thread has the user lock and flushes the layered window. **Measured** on step10: a hang after 5 rounds, without any help for the fault. Wine 11.23 draws with the surface locked too, read, not run.

R102: between the drawing and the change of the attributes the surface was let go, so another thread could send the new picture with the old shape. **Source**, not made to happen.

## The fix

If the source is the DC of a window, the part that is needed is copied to a bitmap before the surface is locked. A memory DC, the usual source, is used as before. Drawing, attributes and putting the dirty part aside are done with the surface locked once.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step12 applies to Wine 11.23 with --fuzz=0, the changed DLL builds here. The build is step12 |
| L2 | with the other corrections of step12, KWin and Weston in Xvfb: see [the review](../../../docs/compatibility/review-step10.md#nothing-else-broke). The tests of Wine weren't run |
| L3 | [lock-stress](../../../docs/wine-repro/winewayland-lock-stress/README.md) `source`: 8533 to 9653 rounds, no hang, no call failed. [layered-parts](../../../docs/wine-repro/winewayland-layered-parts/README.md): the same as with narrow-shape alone |
| L4 | not run |

<!-- winum-test: l3-only: trial only. Windows has the function, so a test for Wine that passes on Windows is needed before patches/series -->

## Open

- With winewayland a window as the source gives nothing to see, before and after the patch (layered-parts 45, 46). What Windows shows is in the measurement that waits.
- window_surface_set_shape() can still send a picture during the change, for windows with a region.
