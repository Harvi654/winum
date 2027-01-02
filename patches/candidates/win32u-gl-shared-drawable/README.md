# Threads that present the same picture wait for ever

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step38, not in patches/series. For R188 of the [review of step37](../../../docs/compatibility/review-step37.md).

In plain words: a program draws a picture with one thread and lets several threads show it at the same time, in a window of another program. They got into each other's way, and all of them could stop for ever.

## The problem

Windows lets a thread call SwapBuffers() without an OpenGL context of its own. Wine then shows what another thread has drawn, so both use the same drawable. For a window of another process that has a swapchain of three images, and nothing kept two threads from using it at once.

**Measured** with [crowd](../../../docs/wine-repro/win32u-gl-shared-drawable/README.md), two different faults:

- **Without any fault made on purpose:** four threads, 60 frames each. In step34, step35 and step37 none of them comes back. Two threads had no problem in one run.
- **R188:** three threads hold the three images and can't import them, a fourth one waits. In step37 the three give theirs back without waking it, and it waits for ever. step35 is right here, so this was new since step36.

**Not affected:** threads with a context of their own. Each has its own drawable and its own swapchain, seen in the trace: four of them for four threads. So no program is known that has this problem.

## The fix

A lock in each such drawable, held while it is presented and while its buffers change their size. Then only one thread ever waits for an image, and what [win32u-swapchain-destroy-refused-v2](../win32u-swapchain-destroy-refused-v2/README.md) took for granted is true.

To wake the others again when an image is given back was no way: that overwrites the message that the swapchain is gone (R183).

**Price:** if the other process is slow, all threads that want to present this drawable wait, one after another. Before, they waited too, each for an image.

**Not looked at [?]:** whether a thread without a context shows the right picture. The framebuffer object belongs to the context of the thread that made it. That is as in Wine 11.23.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, Windows has no such swapchain |
| L2 | [with the other changes of step38](../../../docs/compatibility/review-step37.md#tests-of-step38) |
| L3 | crowd: 240 of 240 frames with four threads, and all four come back when the images can't be imported. **Here without a graphics card,** the images are carried by a stand-in |
| L4 | waits |

<!-- winum-test: l3-only: an image shared between two Linux processes, Windows has no counterpart; the test is crowd -->
