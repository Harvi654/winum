# A window comes back on the screen when the pointer finds it outside

Status: **trial**, waits for review. Not in patches/series. In step4. After winewayland-crop-moves-clients.

In plain words: on Wayland nobody tells a program where its window is. Wine keeps the last position it knows. After a maximized window was restored by the desktop that is -8, -8, as the frame of a maximized window lies outside of the screen. Windows never lets the mouse leave the screen, so Wine holds it at 0, and the first 8 points at the left and at the top get no mouse. There are the 4 points for dragging.
Now a window that has the mouse where the screen can't be is moved back on it.

**Seen in AutoCAD** with step3-edge: the left edge, the left upper corner and the upper edge couldn't be dragged, the five others could. In the maintainer's video the crosshair of AutoCAD stops 7 to 8 points before the edge of the window, while the mouse goes on. How the window came to -8, -8 wasn't traced **[?]**.

[edge-drag.exe own X Y](../../../docs/wine-repro/winewayland-window-edges/README.md), edges and corners of 8 that can't be dragged, Weston:

| Position | before | with the patch |
| --- | --- | --- |
| -8, -8 | 5 | **0**, x86_64 and i686 |
| beyond the right lower corner of the screen | 5 | **0** |
| 200, 200, `asked` | 1, the upper edge, which the test leaves out as AutoCAD does | the same |

- The first case with `asked` gives left, top and top left before: just what AutoCAD showed.
- frame-switch, child-order and hit-paths (order, shapes) as before.
- L1: none possible, Windows knows where its windows are.

## Open

- An owned window that has no surface of its own on the desktop keeps its position, so it moves by the same distance against its owner. Windows does that too when a program moves the owner alone.
- A window that hangs out of the screen and isn't a toplevel, a palette for example, isn't moved.
- After the compositor has moved or resized a window, Wine doesn't get the release of the button. The patch forgets its serial, and that is all. **GetAsyncKeyState( VK_LBUTTON ) still says that it is pressed**, 8 of 8 times 0.4 seconds after the release, with step3-edge too (edge-drag.exe own, with a line for it, Weston). A defect of its own, to be corrected separately: a program that asks for the button may think that something is being dragged. Windows takes the release in its own loop, so the program must not get a WM_LBUTTONUP for it.
- A program that refuses to be moved is asked again with each movement of the mouse there.
