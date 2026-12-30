# No 24-bit format for a swapchain of another process

Status: **trial**, waits for review and for L4. Not in patches/series. In step16, new, found while R122 was answered. See the [review of step15](../../../docs/compatibility/review-step15.md).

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
| L4 | not run |

<!-- winum-test: l3-only: a driver without such a format isn't there -->

## Open

- Not run, there is no driver to run it with.
