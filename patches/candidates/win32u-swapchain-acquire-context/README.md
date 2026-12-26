# A frame is copied to a new swapchain with the application's OpenGL state

Status: candidate, waits for review. Not in patches/series. In the trial build
pr14-core-2. Applies to wine-11.23 with patches/series; 12.0-rc3 has the same code.

In plain words: Wine copies a finished picture into the memory another program shows.
It has its own OpenGL settings for that. When the shown window had just changed its size,
Wine went back to the settings of the application too early, and a cut-out the
application had set also cut the copy.

## Cause (source)

framebuffer_swapchain_acquire_image() creates a new swapchain, and if its size differs calls
opengl_drawable_flush(). framebuffer_surface_flush() ends with make_client_context_current().
present_framebuffer_surface() goes on as if its own context were current.

## Measured, 2026-12-26

[resize.c](../../../docs/wine-repro/win32u-gl-resize/README.md) `race`, x86_64, container without GPU, with
a diagnostic line at the copy (not in the patch):

| | copies | with the application's context and scissor box |
| --- | --- | --- |
| before | 690 | 168 |
| with both patches (this one and win32u-gl-resize-keeps-frame) | 645 | 0 |

What such a copy looks like is not measured: without a GPU the shared images are placeholders. That it is
part of the scrambled Home page in Inventor is a hypothesis until the next run.

<!-- winum-test: l3-only: a copy between two processes inside of Wine, no Windows counterpart -->
