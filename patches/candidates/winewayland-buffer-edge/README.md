# The edge of a window isn't mixed with white

Status: **trial**, waits for review. Not in patches/series. In step9.

In plain words: Wine's pictures are a bit larger than the window, the rest is white and cut off. When the desktop enlarges or shrinks the window, it smooths the edge and a little of the white gets in. That is a white line. Now the rest has the color of the edge.

## The problem

Inventor on step8, KDE, 2026-12-28, with a video: at every click with the right mouse button white lines at the bottom, one pixel high, over the whole width. They move with the animation of KWin that opens and closes the window of the menu.

get_surface_rect() in win32u/dce.c rounds the size of a surface up to a multiple of 128. 1080 becomes 1152, 1920 stays. That fits: a line at the bottom, none on the right. The driver names the part to show with wp_viewport_set_source(). The protocol leaves it
to the compositor whether it mixes in pixels from outside of that part when it scales.

Wine 11.23 does both already, so it isn't from pull request 14. That KWin 6 makes the line this way was concluded, and confirmed by L4: with the patch it is gone. KWin 5.27 without a GPU doesn't show it.

## The fix

Before a buffer is attached, repeat the last row and the last column once outside of the window, and add them to the damage.

## Validation

| Level | |
| --- | --- |
| L0 | the changed DLL builds here. The whole build is step9 |
| L2 | together with win32u-layered-first-picture, see [there](../win32u-layered-first-picture/README.md#validation) |
| L3 | [layered-white.exe](../../../docs/wine-repro/winewayland-layered-white/README.md): the row below the window was white in every picture of step8, with this in none of the layered window |
| L4 | Inventor 2027 on step10, 2026-12-29, DirectX 12, KDE, AMD: **the lines are gone**. So the white row was their cause. AutoCAD 2027 on step24, 2026-12-31: right |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- When a part of the window is cut away (content_rect), the pixels outside are those of the window's own frame. Not changed.
- Fractional scales, 1.25 and 1.5, should gain from it too. Not measured.
- Pictures of OpenGL and Vulkan have the exact size, they don't need it.
