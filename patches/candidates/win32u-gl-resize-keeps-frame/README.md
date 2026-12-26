# A drawn OpenGL frame is lost when its window changes size before the swap

Status: candidate, waits for a measurement on Windows and for review. Not in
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

Chrome with ANGLE on OpenGL: 151 of 151 frames shown (147 of 147 without). cycles.c `exit`: 192 of 192.

## Open

- What Windows shows for these cases. The alignment and the black rest are a choice until then.
- Inventor: whether the scrambled or black Home page is gone.

<!-- winum-test: pending: resize.c on Windows -->
