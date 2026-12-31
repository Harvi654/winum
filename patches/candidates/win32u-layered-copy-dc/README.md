# The bitmap of a layered window isn't free yet

Status: **trial**, waits for review. Not in patches/series. In step16, new, answers R117. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: two threads that draw the same transparent window could get in each other's way, and one picture was lost.

## The problem

Found by Codex in the source. **Measured** with [ulw-threads](../../../docs/wine-repro/win32u-ulw-failed/README.md) and a wait of 2 ms at the place in question: 14 of 5673 calls of UpdateLayeredWindow() failed, each with "Bitmap already selected in another DC". Without the wait it wasn't seen.

## The fix

The DCs are deleted before the surfaces are unlocked. The color key and the alpha are read and set in the same step.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | the tests of Wine weren't run. Our own tests for windows, mouse, dialogs and locks: see the review |
| L3 | ulw-threads: 0 calls failed of 9048 (x86_64) and 8789 (i686) |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: a race between two threads inside of Wine -->

## Open

- Not known from a CAD program.
