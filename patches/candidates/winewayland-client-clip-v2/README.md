# The graphics are cut where other windows cut them, v2

Status: **trial**, waits for review. Not in patches/series. In step6. After winewayland-window-on-screen-v2. [v1](../winewayland-client-clip/README.md) says what it is for, and stays as it was reviewed.

## Why v2

Codex's twelfth review, R79, R80 and R84. [present-race](../../../docs/wine-repro/winewayland-present-race/README.md) holds an image back, or lets it fail, and changes the window in the meantime:

| | step5 (v1) | v2 |
| --- | --- | --- |
| present-race, 9 cases, x86_64 | 4 right | **9** |
| the same, i686 | - | **9** |
| points drawn outside of the parent after a failed image | 45000 to 48000 | **0** |

- **R80, measured:** after a failed image the driver showed all of the buffer, over the edge of the parent. Now it shows it in the visible part. It keeps the size only if the old image and the failed one have the same.
- **R84, measured:** what changed while an image was on its way wasn't seen until the next one. Two reasons: the change wasn't committed, and nothing sent it (`wl_display_flush`). The second was found with the test, not by the review. How much each of them did alone wasn't measured.
- **R79, read in the source:** a flag stood for "an image is on its way", and two can be: the old and the new swapchain of a window, on two queues. Now they are counted, and with different sizes all of the buffer is shown until one has been given alone. **It couldn't be made to happen here:** Mesa 25.2 (lavapipe, one queue) refuses the image of the retired swapchain with VK_ERROR_OUT_OF_DATE_KHR. v1 and v2 stay connected. Other drivers weren't tested.

ancestor-clip 18 of 18 with OpenGL and Vulkan, and with another process and OpenGL, x86_64 and i686; `stress` too. dialog-owner, frame-switch, edge-drag, hit-paths as before.

## Open

- **Another process with Vulkan: 2 of 18.** The same in step4 and step5, so it isn't a matter of this patch. It wasn't written down before: the table of v1 has "another process, OpenGL" only.
- child-order: 3 of 80 points as before. In one run of nine the first case had no graphics at all. It didn't come again in 143 further runs of that case, nor in as many of step5. **[?]**
- The other points of v1.
