# A program waits for ever for pictures of a swapchain that is gone, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step36, in place of [version 1](../win32u-swapchain-destroy-refused/README.md), which stays as it is in step35, not in patches/series. Needs [win32u-swapchain-lost-image](../win32u-swapchain-lost-image/README.md).

The problem and the first part of the fix are described with version 1: the swapchain ends, its lock is refused, and the other process is told with the highest value of the fence.

## What is different

**R183 of the [review of step35](../../../docs/compatibility/review-step35.md),** a hypothesis there. **It is right, measured:** [the case "backfail"](../../../docs/wine-repro/wayland-k1/lost-image.md#the-message-is-overwritten-r183).

1. The swapchain ends, the lock is refused, and the fence gets the highest value.
2. The process that draws has an image of it that can't be imported. It gives the image back itself, and sets the fence to the ordinary next value. That is a lower one, and the message is gone.
3. It sends its three images, nobody returns one, and it waits **for ever.**

Two faults at once are needed for that, so it is rare. The fix is small: only the process that draws ever waits for an image. If it gives one back itself nobody has to be woken, so it doesn't touch the fence any more. What the process of the window does stays the same.

**Source:** two threads of a program that draw into the same window with one drawable could wait for each other's image. They would also use the same swapchain without a lock, which doesn't work before this patch either.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, Windows has no such swapchain |
| L2 | [with the other changes of step36](../../../docs/compatibility/review-step35.md#tests-of-step36) |
| L3 | "backfail": version 1 waits for ever, now all pictures are drawn, with one new swapchain and no handle left. "back" as before. **Here without a graphics card,** the images are carried by a stand-in |
| L4 | waits |

<!-- winum-test: l3-only: an image shared between two Linux processes, Windows has no counterpart; the test is cycles -->
