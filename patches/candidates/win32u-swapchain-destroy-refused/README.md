# A program waits for ever for pictures of a swapchain that is gone

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step35, not in patches/series. Needs [win32u-swapchain-lost-image](../win32u-swapchain-lost-image/README.md).

In plain words: if the server has no memory in one certain moment, the program that draws into the window of another one stops for ever.

## The problem

**R180 of the [review of step34](../../../docs/compatibility/review-step34.md),** a hypothesis there. It can be made to happen, [the case "back"](../../../docs/wine-repro/wayland-k1/lost-image.md#the-swapchain-ends-and-nobody-is-told-r180):

1. A window gets another size. The process that owns it ends the swapchain. It has to lock it for that, to mark it as gone, and the lock is refused. It is freed all the same.
2. The window gets its old size back before the other process draws again. That one sees nothing different.
3. It sends three pictures. Nobody knows that swapchain any more, so none is returned. It waits for the fourth **for ever.**

With a lock that isn't refused all is well, the same test without the fault ends. The review's own example, three pictures away while the window ends, doesn't stop anything: those pictures are returned first. Two such cases were tried.

## The fix

The fence is signaled also then. Setting it needs no memory in the server. The other process wakes, sees that no picture has come back, and makes a new swapchain. That part is from win32u-swapchain-lost-image.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, Windows has no such swapchain |
| L2 | [all seven changes of step35 together](../../../docs/compatibility/review-step34.md#tests-of-step35) |
| L3 | the case "back": before, the program waits for ever; now it draws all its pictures, with one new swapchain. Sixteen other cases of the same program end as before. **Here without a graphics card,** the images are carried by a stand-in |
| L4 | waits |

<!-- winum-test: l3-only: an image shared between two Linux processes, Windows has no counterpart; the test is cycles -->
