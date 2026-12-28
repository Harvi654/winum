# The button is released after a window was dragged

Status: **trial**, waits for review. Not in patches/series. In step5. After winewayland-client-clip.

In plain words: when a window is moved or resized, the desktop takes over the mouse. It doesn't tell Wine that the button was let go. So Wine believed that it is still pressed, until the next click. A program that looks at the button believes that something is being dragged.
And the server of Wine raises the window under the mouse only while no button is pressed.

Found with a line added to edge-drag.exe, then measured with [drag-release](../../../docs/wine-repro/winewayland-drag-release/README.md).

- The driver remembers which window and button it gave to the desktop, and releases the button when the mouse comes back, or when the desktop says that the resize is over.
- The button stays down for the program while the window is resized, as in Wine's own loop.

| 4 drags, Weston, x86_64 and i686 | before | with the patch |
| --- | --- | --- |
| button down 0.4 seconds after the release | 4 | **0** |
| button down at WM_EXITSIZEMOVE | 3 of 3 | 0 of 3 |

hit-paths, child-order, frame-switch, ancestor-clip and edge-drag as before.

**[?]** Inventor with step4: the maintainer has to click once near an edge before the cursor for dragging appears. A button that stayed down fits that after a window was dragged, not before. Not measured there.

## Open

- The window gets one WM_LBUTTONUP or WM_NCLBUTTONUP for it. winex11 does the same, Wine's own loop doesn't.
- While a window gets larger at the right, it gets WM_MOUSEMOVE with the button, as the pointer stays at its old place for Wine. As before.
- If the mouse doesn't come back to a window of the program after a move, the button stays down until it does.
- WM_SYSCOMMAND returns while the window is still being dragged. On Windows it returns at the end. As before.
- L1: the patch is in the Wayland driver. What Windows does is asked by [a package](../../../docs/wine-repro/windows-measure-drag-2026-12-28/README.md), no result yet.
