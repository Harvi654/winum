# A program waits for ever for a shared picture that got lost

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step32, not in patches/series. Goes on top of [win32u-swapchain-post-failure-v2](../win32u-swapchain-post-failure-v2/README.md).

In plain words: a program that draws into the window of another one has three sheets of paper. The other one shows a sheet and gives it back. If it couldn't give a sheet back, nobody was told. When all three were gone, the program that draws waited for one and never went on, and its window stood still. Now it is told, throws the pad away and takes a new one.

## The problem

R169 of the [review of step31](../../../docs/compatibility/review-step31.md). d3dkmt_swapchain_release_image() in the process of the window locks the mutex of the swapchain first. If the server refuses that, the function returned, the image stayed away, and the fence stayed as it was. The process that draws waits for that fence, 100 ms at a time, and goes on waiting as long as the process of the window lives.

**Measured** with [cycles.c and fault.c](../../../docs/wine-repro/wayland-k1/lost-image.md), where the server refuses it: once is harmless, two images are left. After three times **step31 doesn't go on**, stopped by the test after 15 s.

The mutex is the part that can be refused: a wait for it needs memory in the server. Setting a fence and giving the mutex back need none (source, server/d3dkmt.c). Nobody has reported it, and no program was seen with it.

## The fix

- If the mutex can't be locked, the fence is set to its highest value. That wakes a process that waits.
- An image that is returned always changes the value of the fence. So a process that was woken, and finds neither a free image nor another value, knows that one is lost. It returns STATUS_GRAPHICS_ALLOCATION_CONTENT_LOST, and the caller makes a new swapchain as it does in other cases.
- As long as another image is free nothing is different. The next image that is returned sets the fence to its usual value again.

It can come to a new swapchain a little too early: one image is lost, the two others are still on their way. Then two frames that were handed over may be dropped. The next one is shown.

## Not corrected

d3dkmt_swapchain_destroy() locks the mutex too, to tell the other process that the swapchain ended. If that is refused, it prints an ERR and doesn't set the fence. A process that waits at this moment would go on waiting as long as the window lives **[?]**. That is read in the source, no order of events was found yet that does it. With refuseall the destruction is refused three times, but nobody waits for that swapchain any more.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, the swapchain between processes is inside Wine |
| L2 | win32u d3dkmt 0 failures. user32 win and msg the same 18 and 59 failures as step31. KWin 5.27, x86_64 |
| L3 | cycles.c, Weston, x86_64 and i686: with refuse, refuse3 and refuseall all frames are drawn and no handle is left. foreign, vanish, pair, kill, post, export and both as before. Without a graphics card |
| L4 | waits |

<!-- winum-test: l3-only: a swapchain between two Wine processes, Windows has no counterpart; the test is cycles.c with refuse3 -->
