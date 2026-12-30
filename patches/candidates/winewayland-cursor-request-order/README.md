# A cursor isn't replaced by an older one

**Replaced on 2026-12-30 by [winewayland-cursor-request-order-v2](../winewayland-cursor-request-order-v2/README.md).** This one stays as it was reviewed.

Status: **trial**, waits for review and for L4. Not in patches/series. In step12. Answers R96 of the [review of step10](../../../docs/compatibility/review-step10.md).

In plain words: two threads set the cursor of a window shortly after each other. The first one could be slower with its picture, and the older cursor stayed.

## The problem

[winewayland-cursor-lock](../winewayland-cursor-lock/README.md) makes the picture before the pointer is locked, for the sake of a hang. Since then two requests can pass each other. **Measured with a wait of 100 ms** at that place: 28 of 70 checks had the old cursor. Without the wait it never happened in 18 checks.

## The fix

Each request gets a number while the data of the window is locked. A request that is older than what is shown is dropped.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step12 applies to Wine 11.23 with --fuzz=0, the changed DLL builds here. The build is step12 |
| L2 | with the other corrections of step12, KWin and Weston in Xvfb: see [the review](../../../docs/compatibility/review-step10.md#nothing-else-broke). The tests of Wine weren't run |
| L3 | [cursor-order](../../../docs/wine-repro/winewayland-lock-stress/README.md): with the same wait 0 of 70 |
| L4 | not run |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- A change of the scale in between is only read.
