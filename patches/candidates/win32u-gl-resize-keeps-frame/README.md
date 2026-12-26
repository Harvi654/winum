# A drawn OpenGL frame is lost when its window changes size before the swap

Status: candidate, waits for a decision about the alignment and for review. Not in
patches/series. In the trial build pr14-core-2. Goes on top of win32u-swapchain-acquire-context.

In plain words: a program draws a picture and hands it over. If the window changed its size in
between, Wine took new, empty memory for the picture and showed that. On a real
graphics card the memory is not empty but holds pieces of older pictures.

## Cause (source)

SwapBuffers calls opengl_drawable_flush(), which notices the new size and allocates the color
buffers again, before the frame in them is presented. A new swapchain of another size does the same.
glTexImage2D without data leaves the contents undefined. The buffers were also allocated again when the
window was only reported as changed, with the same size.

## Fix

Allocate only for another size and copy the colors, aligned to the top left corner. The rest is black.
Depth and stencil are not kept. Affects offscreen windows: children, windows of
other processes, multisampled formats. A window that the driver draws directly is not changed.

## Measured, 2026-12-26

[resize.c](../../../docs/wine-repro/win32u-gl-resize/README.md), container, llvmpipe, front buffer after the swap:

| | before | with the patch |
| --- | --- | --- |
| larger, smaller; x86_64 | 0 of 4 colors | 4 of 4 |
| larger, smaller; i686 | not run | 4 of 4 |
| larger, smaller; four samples, x86_64 | 0 of 4 | 4 of 4 |
| race, x86_64 | 164 of 690 frames bad | 0 of 645, 0 of 565 |
| race, i686 | 140 of 596 | 0 of 580 |
| race with win32u-swapchain-acquire-context alone | 187 of 777 | |

Pixel formats (R34), `resize.exe formats`, x86_64 and i686, each against the same frame without a change of the size, colors and alpha:

| | before | with the patch |
| --- | --- | --- |
| RGB 10-10-10 and 8-8-8, with and without alpha, 0 and 4 samples | 0 of 8 right (x86_64) | 8 of 8 |
| the 8-8-8 ones with sRGB, conversion off and on | 0 of 8 (x86_64) | 8 of 8 |
| RGB 5-6-5, 0 and 4 samples | nothing can be drawn at all, GL error 506 | the same, not caused by this patch |
| 10-10-10 and 5-6-5 with sRGB | offered, but no window can use them | the same |
| floating point, stereo | not offered by llvmpipe, **not tested** | |

Chrome with ANGLE on OpenGL: 151 of 151 frames shown (147 of 147 without). cycles.c `exit`: 192 of 192.

## Open

- **Alignment.** [Windows 10 and 11](../../../docs/wine-repro/windows-measure-2026-12-26/README.md) keep the frame and leave the new part black, as this patch does, but
  put the old frame at the bottom left. The patch puts it at the top left. That was measured with the software OpenGL of Windows only. A driver of a graphics card may
  differ. Not changed while the build with it is being tested; a v2 should follow the measurement.
- The formats (R34) on Windows, that needs a real driver there.
- Floating point and stereo formats, and other drivers.
- Inventor: whether the scrambled or black Home page is gone.

<!-- winum-test: pending: differs from Windows in the alignment, formats not measured -->
