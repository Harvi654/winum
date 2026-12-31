# The mouse isn't held tighter than on Windows

Status: **trial**, waits for review. Not in patches/series. In step8. After winewayland-window-info, needs [winewayland-window-shape-input-v2](../winewayland-window-shape-input-v2/README.md).

In plain words: a program can tell Windows to keep the mouse in a rectangle of the screen. A Wayland compositor can keep it only in one window, and there only where that window takes the mouse. Wine asked for that also when the window was smaller
than the rectangle or had holes. Then the mouse was locked up in the window, or in the few parts of it that are drawn. Now Wine asks only if the window fills the whole rectangle.

## The problem

Inventor on step7, KDE, 2026-12-28, with a video of the same on Windows: after a right click the mouse is as if pulled to the menu, it slides along the edges of what is drawn and gets out only now and then. In the video its tip stands on the last
pixel of the menu.

Two things that are each right by themselves:

- win32u, clip_fullscreen_window(): a foreground window of the size of the monitor gets the mouse clipped to the monitor. Windows doesn't do that. It is harmless as long as the window takes the mouse everywhere.
- winewayland-window-shape-input: the compositor learns which parts of a window take the mouse. The protocol (zwp_pointer_constraints_v1) holds the pointer in the common part of the region that is asked for and that shape.

**That the menu is a layered window of the size of the screen, or that Inventor clips the mouse, is concluded from the video, not traced [?].** Both lead to the same place, and the patch covers both.

The dialogs were wrong before our patches too: WAYLAND_ClipCursor() of Wine 11.23 confines to the common part of the rectangle and the foreground window. Read there, measured with step7.

## The fix

- Confine a visible pointer only if the window takes the mouse in all of the rectangle. The frame of a window around its visible part counts as part of it, or a program that clips to its own window rectangle would lose the clipping.
- Decide again when the shape changes. The rectangle is remembered for that. It happens in a flush, so win32u isn't asked for anything.
- A hidden pointer is locked as before.

**What it costs:** with a rectangle larger than the window the picture of the pointer can leave the rectangle. The program doesn't see that, the server keeps the positions inside. The other way round, a mouse that can't get where Windows lets it, is worse.
A window with a hole anywhere in the rectangle loses the confinement, too.

## Validation

| Level | |
| --- | --- |
| L0 | the changed DLL builds here. The whole build is step8 |
| L1 | the driver has no counterpart on Windows. What the program expects, that the mouse gets everywhere in the rectangle, was measured there with [cursor-clip.exe](../../../docs/wine-repro/winewayland-cursor-clip/README.md): **24 of 24 on Windows 10 and 11**, x86_64 and i686, 2026-12-28 |
| L2 | on-screen 8 of 8, dialog-owner 13 of 13, edge-drag 8 of 8 (two ways), drag-release 4 of 4, as step6 and step7 |
| L3 | [cursor-clip.exe](../../../docs/wine-repro/winewayland-cursor-clip/README.md) in KWin 5.27: step7 18 of 24, **with this 24 of 24**, x86_64 and i686. clip-stress.exe without a hang |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- Since this patch a flush takes the lock of the pointer. That made the hang of step9 possible, see [winewayland-cursor-lock](../winewayland-cursor-lock/README.md). clip-stress.exe didn't find it: its window stays, so the compositor doesn't tell about a pointer in a new window. step8 didn't hang in the same test, but use this patch only together with that one.
- Several windows of a program in one rectangle: a compositor can't hold the mouse in all of them together.
- A program that draws its window with holes and wants the mouse kept in the rectangle, a game with an overlay for example, isn't confined on the screen.
- Whether win32u should clip to the monitor for a layered window at all. It is Wine's own choice, not changed here.
- Notes for a Wine bug report: a dialog with a caption is the foreground window, ClipCursor() with the rectangle of its owner. On Windows the mouse reaches the owner, in winewayland it stays in the dialog.
