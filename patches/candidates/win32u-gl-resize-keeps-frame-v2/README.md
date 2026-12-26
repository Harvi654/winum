# A drawn OpenGL frame is lost when its window changes size, v2

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-4. It replaces
[v1](../win32u-gl-resize-keeps-frame/README.md), which has the description and the other measurements, and
**which has a defect: do not use it**. pr14-core-2 and pr14-core-3 have v1.

In plain words: v1 kept the picture when the window changed, but sometimes told the graphics card the wrong width of the sheet it
is copied to. The card then writes the rows to wrong places.

## Cause

present_framebuffer_surface() has two sizes: that of our own buffers and that of the image of the other process. v1 needed both and gave
the first one to p_texture_import(), which needs the second. They are the same except while a window changes its size.

## Measured, 2026-12-26

A line was added to the build that prints both sizes, then `resize.exe race`, container, x86_64:

| | v1 |
| --- | --- |
| images attached | 770 |
| with a size that is not theirs | 76 |

The container can't show the effect: it has no GPU, and images are not really shared there. That is also why the tests of v1 passed.
In v2 the import gets the size of the image, one word is different. `race`: 0 of 620 frames bad.

**Inventor:** with pr14-core-3 the Home page was once seen as blocks that are moved step by step, and once black. The log had five errors from
present_framebuffer_surface(). A wrong width of an image in tiles, and an image that the driver refuses, would look like that. **The run with pr14-core-4 showed
otherwise:** the errors are gone, the page is still scrambled at times. See [win32u-gl-foreign-window](../win32u-gl-foreign-window/README.md).

## Open

- Alignment: Windows (GDI Generic) keeps the frame at the bottom, this patch at the top. Left or right is not known, the test had no marks for it (R51).
  `resize.exe edges` now has them. A Windows with a real graphics driver is needed as well.
- If the import fails, the image is still queued with its old contents.
- The other open points of v1.

Windows 10 and 11 (GDI Generic) keep the frame at the left and at the **bottom**, [measured](../../../docs/wine-repro/windows-measure-gl-2026-12-26/README.md)
on 2026-12-26. This patch keeps it at the left and at the top. To be changed in a new version, after it is known what a driver of a graphics card does.

<!-- winum-test: pending: differs from Windows in the alignment, formats not measured -->
