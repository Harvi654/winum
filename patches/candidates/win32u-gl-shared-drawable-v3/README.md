# Threads that present the same picture wait for ever, version 3

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step40, in place of [version 2](../win32u-gl-shared-drawable-v2/README.md), which stays as it is in step39, not in patches/series.

Version 1 describes the problem, version 2 what happens while the lock isn't held. Everything here was measured with [crowd](../../../docs/wine-repro/win32u-gl-shared-drawable/README.md).

## What is different

**A program could stop for ever at its second frame. In step39 too, and found here by chance.** If the other process doesn't give us a swapchain, the frame is drawn to our own surface of the window instead. That one is set so that it never waits for the compositor. But OpenGL sets that only for the surface that is in use in that moment, and if the window got another size just before its first frame, none was. Then the second frame that went this way waited for an answer that never comes, with the lock held, and the other threads waited for the lock. It was seen in about one of a hundred runs on a busy computer. With a window that changes its size in the right moment, and a build where no swapchain is made, it happens each time, with one thread and one context. Now it is set again where the surface is in use for certain.

**The program's handlers ran with our OpenGL context (R200). Older than all of this, Wine 11.23 does it too.** While we wait for the other process, messages that are sent to the program are handled. A handler that uses OpenGL then saw our settings in place of its own, and what it changed was lost, or changed ours. Now the context of the program is in use for that time.

**Nobody looked whether our context could be used (R202).** It could not, often: our own surface of the window can only be in use in one thread, and the one that had drawn kept it. In step39 1981 of 2162 tries failed with four threads that share a picture. Nothing was seen of it, because a frame for the other process doesn't need that surface. Now it is only used to draw to it, and a thread without a context gives it back. If our context can't be used after the wait, the new swapchain is given back and nothing is drawn.

**The size and the interval are written with the lock held (R201).** The lock isn't held for all of opengl_drawable_flush(), only where they are written.

## What stays

- If no swapchain can be had, and another thread is drawing to our own surface in that moment, the frame is lost. There is a warning in the log.
- Several threads may ask for a swapchain at the same time, and all but one give theirs back.
- The threads without a context rely on Mesa: it knows the same framebuffer in all contexts that share their objects. OpenGL doesn't promise that, and with NVIDIA it isn't tested **[?]**.
- Which picture Windows shows last when a call comes inside another one isn't measured **[?]**.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, Windows has no such swapchain |
| L2 | [with step40](../../../docs/compatibility/review-step39.md#tests-of-step40) |
| L3 | crowd, x86_64 and i686: nobody waits for ever, no swapchain is left, the program's context is as it left it. **Here without a graphics card,** the images are carried by a stand-in |
| L4 | waits |

<!-- winum-test: l3-only: an image shared between two Linux processes, Windows has no counterpart; the test is crowd -->
