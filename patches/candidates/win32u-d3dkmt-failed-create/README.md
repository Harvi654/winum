# A failure is taken for a handle

Status: candidate, new, waits for review. Not in patches/series. In the trial build pr14-core-6, on top of
[win32u-swapchain-own-images-v2](../win32u-swapchain-own-images-v2/README.md).

In plain words: a function should say "here is number 5" or "I have nothing". When it had nothing it gave the number of the error, and the
others went to look for a sheet with that number.

## Cause

d3dkmt_create_resource(), d3dkmt_open_resource(), d3dkmt_create_sync() and d3dkmt_open_sync() return a handle, and 0 when they fail. When the first step inside
of them fails they return the NTSTATUS. All callers, in opengl.c and vulkan.c, test for 0. The same in vanilla Wine 11.23, from the source.

d3dkmt_swapchain_create() stopped at an image that it did not know, but made the swapchain all the same. Its producer then waited for a free image forever.

## The fix

- The four functions return 0.
- d3dkmt_swapchain_create() fails if an image is missing, and frees the images that it was given in each case of a failure.
- A swapchain that is destroyed also frees the allocation object of its images. Before, three small objects (memory and a number in the
  table of the process, no NT handle) stayed for each swapchain. From the source, not measured.

## Measured, 2026-12-26

[fault.c](../../../docs/wine-repro/wayland-k1/fault.c) lets the server refuse image 1, 2, 3, 1, 2, 3 in six attempts one after another. Container, without a GPU:

| | pr14-core-5 | v2 of own images and this patch |
| --- | --- | --- |
| x86_64 | the producer hangs after the second failure, it has to be ended | six failures, then a swapchain with three images, 12 frames drawn |
| i686 | not run | the same |
| handles of the host afterwards | | not more than before |

**Correction, 2026-12-27 (R73):** "12 frames drawn" are 12 calls of SwapBuffers(). Six of them had no swapchain and ended with the failure, the other six went through the new one, all with its first image,
because the presenter gives it back before the next frame. That all three images could be made is known from the swapchain, which is only created with all of them. The measurement was repeated on both
architectures with a judge that checks which request, attempt and image each failure belongs to: [review-v12](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v12.md).

That the context is right again is shown by the frames that follow in the same process, and by the host, which goes on drawing. It is not asked for directly.

Not tested: a failure of the lock or of the fence of a swapchain, and no memory. Vulkan uses the same functions, it was only read.

<!-- winum-test: l3-only: the failure is made between Wine and its server, no Windows counterpart -->
