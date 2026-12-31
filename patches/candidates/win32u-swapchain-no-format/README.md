# No 24-bit format for a swapchain of another process

Status: **trial**, waits for review. Not in patches/series. In step16, new, found while R122 was answered. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: a check that was missing. If a graphics driver has no usual format at all, the call fails instead of using one that doesn't exist.

## The problem

**Source.** The search for a format could end without one, and the number after the last one was used. No driver that we know has none.

## The fix

The call fails and says why.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | the tests of Wine weren't run. Our own tests for windows, mouse, dialogs and locks: see the review |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: a driver without such a format isn't there -->

## Open

- Not run, there is no driver to run it with.
