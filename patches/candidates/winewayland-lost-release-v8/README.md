# A button whose window was closed by the press, version 8

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step32, in place of [version 7](../winewayland-lost-release-v7/README.md), which stays as it is in step31. Not in patches/series.

## What is different

R171 of the [review of step31](../../../docs/compatibility/review-step31.md). Two threads of a program ask for the shared lock at the same time. One gets it, the other is refused. In version 7 the second one went on without the lock for that one event, although the first had it by then. Now it looks again. One line.

**Measured** with [mutex-init](../../../docs/wine-repro/winewayland-release-lost/README.md#the-mutex-in-a-new-process-2027-01-01): version 7 has 5 of 6 cases right, version 8 has 6 of 6. In a real program it wasn't seen, and the harm would be one event without the lock.

Everything that [is still not right in version 7](../winewayland-lost-release-v7/README.md#what-is-still-not-right) stays, with the deviation that the maintainer accepted.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure: on Windows the release always comes |
| L2 | the driver has no tests |
| L3 | mutex-init 6 of 6. sequences: 8 kinds of 20 000 orders with kwin and labwc, 0 wrong. All kinds were run with version 7 |
| L4 | waits |

<!-- winum-test: l3-only: Windows always tells the release; the compositor that doesn't has no counterpart there -->
