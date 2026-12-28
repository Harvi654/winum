# The graphics are cut where other windows cut them

Status: **trial**, reviewed (R79 to R92). **Replaced by [v2](../winewayland-client-clip-v2/README.md) in step6, after the review.** Not in patches/series. In step4 and step5. **AutoCAD, 2026-12-28: nothing stands out of the window any more.** After winewayland-window-on-screen. Step 4 of the [plan](../../../docs/compatibility/consolidation.md), in the place of A02, A03, A10 and A11.

In plain words: an area from the graphics card is a picture of its own that the desktop lays over the window. On Windows a child can't stand out of its parent. The desktop doesn't know this rule, so when AutoCAD's window was made smaller, the drawing stood out of it, and the Start page below the drawing too.

## How

- What is seen of a window the server already knows: cut by all parents and by siblings, for windows of other processes too. B02 (krokosik) asked for it and only looked whether it is empty. Now the box around it is used, with one request in the place of a device context.
- wp_viewport shows this part of the buffer. **A part outside of the buffer ends the program**, so the size of the buffer must be known for every commit. win32u says before and after each Vulkan image that it is given to the host (begin_present, end_present, new in gdi_driver.h). The driver does the same around eglSwapBuffers(). In between nobody else touches it.
- If the size isn't known, all of it is shown: after a change of the size with OpenGL for one commit, and after an error.
- A window that doesn't draw keeps its last image in the size it was made for. It is cut, not stretched.

Codex's four patches had the idea with the viewport, the attached size of EGL and the size of the swapchain. New here: one place for OpenGL, Vulkan and other processes, the region of the server, and the bracket around the present in the place of a limit that never grows again. Neutron has a bracket too, for Vulkan only; read for comparison, nothing taken.

## Measured in the container

[ancestor-clip](../../../docs/wine-repro/winewayland-ancestor-clip/README.md), 18 cases, wrong ones:

| | before | with the patch |
| --- | --- | --- |
| Direct3D 11 through OpenGL | 11 | **0**, x86_64 and i686, and x86_64 at scale 2 |
| the same through Vulkan | 11 | **0**, x86_64 and i686 |
| another process, OpenGL | 11 | **0** |

- 12 seconds of random sizes while it draws, about 1000 changes each: OpenGL and Vulkan on x86_64 and i686, another process on x86_64. No protocol error.
- order-race, frame-switch, child-order (3 of 80), hit-paths (order, shapes) as before.
- L1: the rule was measured on Windows 10 by Codex with client-clip and vk-clip. The patch is in the Wayland driver.

## Open

- **One rectangle.** A panel over the middle or one corner of the graphics is still drawn over by it, these are the 3 points of child-order.
- On Windows a child that was outside as a whole stays black until it draws again (Codex, client-clip). Here its last image comes back.
- NVIDIA: eglSwapBuffers() has to commit before it returns, and to fill in the attached size. Not tested. The same for Vulkan with other drivers than lavapipe.
- Scales between 1 and 2, as 1.25 and 1.5.
- The time per image.
