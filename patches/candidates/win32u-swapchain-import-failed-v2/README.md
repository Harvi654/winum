# A window becomes black when a shared picture can't be opened, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step32, in place of [version 1](../win32u-swapchain-import-failed/README.md), which stays as it is in step31. Not in patches/series. Needs [win32u-swapchain-lost-image](../win32u-swapchain-lost-image/README.md).

The problem and the fix are described with version 1: a picture that can't be opened is left out, and the last good one stays.

## What is different

R170 of the [review of step31](../../../docs/compatibility/review-step31.md). If a picture can't be opened **and** can't be given back, version 1 left the swapchain at once. A new one has no picture, so the window was black. This is **measured** with [import-failed and the word "twice"](../../../docs/wine-repro/win32u-gl-import-failed/README.md#both-fail-2027-01-01):

| | version 1 | version 2 |
| --- | --- | --- |
| new swapchains for eight such frames | 8 | 2 |
| the window | now green, now black in KWin, black in Weston | keeps its picture for the first frames. Black from the fifth on, until a picture is right |
| the next right picture | shown | shown |
| the longest SwapBuffers() | 86 ms | 89 ms, no wait |

Now that picture is one less, and nothing else happens. A new swapchain is made when the program has to wait for a picture, and none has come back since the last look. **Corrected 2027-01-01 (R179 of the [review of step34](../../../docs/compatibility/review-step34.md)):** that is so at the latest when all three are gone. It may be earlier: one is gone and the other two are still on their way to the window. The page and the header of the patch said that only the last lost one leads to it. No picture is returned twice by this (source, the review looked for it). The code is shorter: framebuffer_swapchain_discard_image() isn't needed any more.

Our own hidden surface isn't swapped in this case any more either. Version 1 did that because it had no swapchain after the failure.

**Black is still possible** if it fails more than four times in a row and the pictures can't be given back. Then there is no picture to show. Keeping the old swapchain would mean to wait for a picture that doesn't come.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, Windows has no such import |
| L2 | as [win32u-swapchain-lost-image](../win32u-swapchain-lost-image/README.md#validation) |
| L3 | import-failed: 8 of 8, KWin i686 and Weston x86_64. With "twice": 5 of 5, Weston i686; version 1 has 3 of 5 there (x86_64). **Here without a graphics card,** the images are carried by a stand-in |
| L4 | waits |

<!-- winum-test: l3-only: an image shared between two Linux processes, Windows has no counterpart; the test is import-failed -->
