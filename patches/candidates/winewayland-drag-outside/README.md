# The pointer outside of the window while a button is held

Status: **trial**, right in Inventor, waits for review. Not in patches/series. In step14.

In plain words: when something is dragged, Wine told the program that the mouse never leaves the window where the drag began. The edge of Inventor's model tree is a window 5 points wide, so the program never heard of more than 4 points at a time.

## The problem

Inventor 2027, the edge of the model tree: it follows slowly and hard, on every build since step5, with DirectX 11 and 12. A video of the maintainer, 2026-12-30, 60 frames a second, measured frame by frame:

| Drag | Mouse went | Edge went | Steps of the edge |
| --- | --- | --- | --- |
| 1 | 227 to 1876 | 228 to 397 | 48 of 57 are 3 |
| 2 | 398 to 1762 | 400 to 809 | 88 of 96 are 4 |
| 3 | 810 to 5 | 809 to 584 | 58 of 70 are -3 |
| 4 | 583 to 5 | 584 to 527 | 38 of 47 are -1 |

**The edge isn't late, it loses the way.** When the mouse stands still, the edge stands still too, over 1000 points away. And within one drag all steps are the same, never more than 4, however fast the mouse is.

map_pointer_to_screen() in wayland_pointer.c brings each position into the window that has the pointer, as rounding can put it slightly outside. That is in Wine 11.23 itself. While a button is held, a compositor tells the position relative to the surface where it was pressed, also outside. Then it isn't rounding.

## The fix

Bring it inside only while no button is held. The server keeps the position on the screen and in the clip rectangle, as before. The X11 driver has no such limit either.

## Validation

| Level | |
| --- | --- |
| L0 | the changed DLL builds here |
| L2 | cursor-clip 24 of 24, dialog-owner 13 of 13, on-screen 9 of 9, edge-drag 8 of 8 and 4 of 4, owner-circle 5 of 5, menu-stress 109 rounds, x86_64. The tests of Wine weren't run |
| L3 | [splitter](../../../docs/wine-repro/winewayland-splitter/README.md) modes 6 and 7 on Weston: 360 and 320 without, 450 with the patch, as asked. x86_64 and i686. [drag-out](../../../docs/wine-repro/winewayland-drag-outside/README.md): all positions right |
| L4 | **Inventor 2027 on step14, 2026-12-30, DirectX 12, KDE, AMD:** the edge of the tree is right, nothing new was found. DirectX 11 not run. **AutoCAD 2027:** the command line can be made larger upward and to the sides better than before, a fault that hadn't been reported. The maintainer thinks it is this correction **[?]**, it wasn't run without it |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- A compositor that moves the pointer to another surface in the middle of a drag sends an enter, and then the driver forgets the button (KWin 5.27.11). There the old limit holds again, inside of the new surface.
- When the window under the pointer is moved by the program, the position can be off for a moment, until the compositor knows its new place. Not seen in the tests (far=0), not excluded.
- Each long step in Inventor also has about 50 ms of computing. See [Inventor](../../../docs/wine-repro/winewayland-inventor/README.md).
