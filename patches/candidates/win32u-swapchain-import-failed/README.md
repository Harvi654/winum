# A window becomes black when a shared picture can't be opened

Status: **replaced** by [version 2](../win32u-swapchain-import-failed-v2/README.md) in step32, stays as it is in step31. Not in patches/series.

In plain words: one program draws into the window of another one, and hands its pictures over. If a picture couldn't be opened, Wine went on as if it were there, and showed an empty one. Now that picture is left out, and the last good one stays.

## The problem

R163 of the [review of step30](../../../docs/compatibility/review-step30.md), found in the source. Both sides import the shared image into OpenGL for each frame with egldrv_texture_import(), and neither looked at the result:

- present_framebuffer_surface(), in the process that draws: it printed that the framebuffer isn't complete, and queued the image without anything in it.
- present_opengl_swapchain(), in the process of the window: it copied from nothing, and swapped the buffers.

**Measured** with [import-failed](../../../docs/wine-repro/win32u-gl-import-failed/README.md), where the import is made to fail. Failure in the process that draws: **the window is black,** in KWin and Weston. Failure in the process of the window: the last picture stayed here also without the patch. What a back buffer has after a swap isn't defined, so that may be different with another graphics driver **[?]**.

**[?]** That a user meets it: the graphics memory or the file handles run out, or the driver lacks the extension. Nobody has reported it. If it fails for every picture, the window stays empty as before, this doesn't draw in another way.

## The fix

- The process that draws looks at the import and at the framebuffer. If one fails, the image is given back with d3dkmt_swapchain_release_image() and not queued, and the next frame is tried as usual. If it can't be given back, the swapchain is left, as it is when an image can't be queued.
- The process of the window copies and swaps only if both are right. The image goes back in any case.

Each of them prints an ERR with the number of the image.

Not looked at, because OpenGL tells it in another way: an error of glEGLImageTargetTexStorageEXT(). Such a texture has no size, so the framebuffer isn't complete, and that is checked. **[?]** Read, not measured.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning. The full build, both architectures: step31, run 53175614511 |
| L1 | nothing to measure, Windows has no such import |
| L2 | win32u d3dkmt 0 failures, KWin, x86_64 |
| L3 | import-failed: 6 of 8 without the patch, 8 of 8 with it, Weston x86_64 and KWin i686. cycles.c, Weston: kill, vanish, pair, post, both, export and destroy, no handle is left. **Here without a graphics card,** the images are carried by a stand-in |
| L4 | [step31](../../../docs/compatibility/review-step30.md#l4-of-step31), 2027-01-01, the maintainer: Inventor 2027 with DirectX 12 and 11 and AutoCAD 2027 all right. The fault itself was never seen in a program |

<!-- winum-test: l3-only: an image shared between two Linux processes, Windows has no counterpart; the test is import-failed -->
