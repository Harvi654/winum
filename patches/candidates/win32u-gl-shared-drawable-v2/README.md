# Threads that present the same picture wait for ever, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step39, in place of [version 1](../win32u-gl-shared-drawable/README.md), which stays as it is in step38, not in patches/series.

The problem, and why there is a lock, is described with version 1. Everything here was measured with [crowd](../../../docs/wine-repro/win32u-gl-shared-drawable/README.md).

**To correct in version 1:** it reads as if Wine 11.23 let several threads share such a drawable in a window of another process. It doesn't, there SwapBuffers() without a context returns FALSE. On Windows it works, and since our [win32u-gl-foreign-window](../win32u-gl-foreign-window/README.md) in this series too. So the hang is a fault of this series. In a window of its own process Wine shares it as well, but there is no swapchain.

## What is different

**The program's own code could run under the lock.** When the window has a new size a new swapchain is needed, and the thread asks the other process for it. While it waits it handles messages that are sent to it, so a handler of the program runs. If that one sends a message to another thread, and that thread waits for the lock, both wait for ever. **Measured: step38 stops at the first such message.** This came out of R197 of the [review of step38](../../../docs/compatibility/review-step38.md). The lock isn't held there any more.

**The program presents again in that moment (R197). Older than all of this, Wine 11.23 does it too.** The inner call gets a swapchain, then the outer one gets one too and forgets the first. It is never destroyed, with its three images in the other process. And the outer call went on with the OpenGL context of the program in place of our own. Now the outer call looks again after it has waited: if there is a swapchain it gives its own back and uses that one. The same rule covers other threads that come in while the lock isn't held.

**A frame could be scaled from the old size (R195).** One thread writes the new size into the drawable and waits for the lock to resize the buffers. Another one has the lock, gets a new swapchain, sees that the drawable has the right size already and presents the old buffers, scaled. Now the swapchain is compared with the buffers.

## What stays

- The size in the drawable and the interval are still written without this lock. A thread that reads them in that moment may see the old value, or a width and a height that don't belong together. It lasts for one frame: whoever writes them waits for the lock next and compares again. To hold the lock for all of opengl_drawable_flush() was not done, as the review advises.
- Several threads may ask for a swapchain at the same time, and all but one give theirs back. With four threads there were 3.5 times as many as needed.
- If the inner call has shown a newer picture, the outer one shows its own after it. What Windows does isn't measured **[?]**.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, Windows has no such swapchain |
| L2 | [with the other changes of step39](../../../docs/compatibility/review-step38.md#tests-of-step39) |
| L3 | crowd: no swapchain is left, no frame is scaled, nobody waits for ever. **Here without a graphics card,** the images are carried by a stand-in |
| L4 | waits |

<!-- winum-test: l3-only: an image shared between two Linux processes, Windows has no counterpart; the test is crowd -->
