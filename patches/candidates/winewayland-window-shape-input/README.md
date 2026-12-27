# winewayland-window-shape-input

For the builds on pull request 14, pr14-core-7. Not in `patches/series`.

## Problem

In Inventor the second point of a rectangle stands still while the mouse moves, then it jumps to it. A click in that time sets no point. That this patch fixes it is a
**hypothesis**, see [the measurements](../../../docs/wine-repro/winewayland-inventor/README.md#the-rectangle-that-stands-still-2026-12-27). The defect below is measured, whatever Inventor does.

## Cause

A window can have parts that nobody sees: outside of its region, pixels with alpha 0 (UpdateLayeredWindow()) or of its color key. win32u gives the driver a shape without them.
winex11 passes it on to the X server, so the mouse goes to the window below. winewayland made these pixels transparent and left the input region of
the surface whole. The compositor sent moves and clicks to the invisible window. The same in Wine 12.0-rc3, from the source.

## The fix

The input region of the surface is made from the shape, when it changes and when the scale or the origin of the surface does.

- More than 2048 parts (or the height of the window, if that is more): one part for each line, from its first to its last visible pixel. Otherwise a dithered window
  sends a hundred thousand requests for each frame, and the compositor has to join them.
- It is called while a window is drawn, with the lock of its window surface. win32u takes the user lock before that one in another place, so this code
  doesn't ask win32u for anything. The first version did, found when reading it again.

## Measured, 2026-12-27

[shape-input.c](../../../docs/wine-repro/winewayland-window-shape-input/README.md), Weston in the container:

| Case, right half of the window | pr14-core-6 | with the patch | server alone (SendInput) |
| --- | --- | --- | --- |
| plain; region made whole; region taken away | top | top | top |
| outside of the region: set before or after the window is shown, window made higher, moved, hidden and shown | below | below | below |
| alpha 0 in UpdateLayeredWindow() | **top** | below | **top** |
| alpha 1 in UpdateLayeredWindow() | top | top | top |
| color key | **top** | below | **top** |
| the whole window has alpha 128 or 0, SetLayeredWindowAttributes() | top | top | top |
| WS_EX_LAYERED and WS_EX_TRANSPARENT, both halves | below | below | below |

i686 and a surface scale of 1.5 the same. owners.c (`chain`, `hidden`) as before.

Cost of a layered window of 800x600 that changes its shape in each frame, milliseconds for a frame, one run with a software renderer:

| | solid | circle | text-like | dither |
| --- | --- | --- | --- | --- |
| pr14-core-6 | 8.4 | 6.5 | 6.6 | 6.8 |
| with the patch | 6.8 | 8.0 | 7.8 | 8.1 |

## Open

- Windows is not measured yet. Microsoft's documentation says that alpha 0 and the color key let the mouse through.
- The server's window_from_point() ignores the shape of layered windows, with every driver. Not part of this patch.
- A window that only OpenGL or Vulkan draws has no shape here, as with winex11.

<!-- winum-test: pending: shape-input.c has to run on Windows first -->
