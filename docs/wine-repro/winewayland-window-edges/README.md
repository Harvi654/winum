# The strip at the bottom and the edges of a window

AutoCAD with step3, maintainer, 2026-12-27: a white strip below the maximized window, and no edge can be dragged. Inventor showed the same before.
A12 to A14 corrected it for one screen, by changing the numbers after the program had calculated them. This asks why the program calculates others.

## What was known

Measured by Codex with AutoCAD, 96 DPI, in the [frame notes](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/docs/wine-repro/winewayland-maximized-frame/README.md). Distance of the client area from the window, left, top, right, bottom:

| | Windows | Wine |
| --- | --- | --- |
| maximized | 8, 8, 8, 8 | 8, 8, 8, **10** |
| restored | 4, 0, 4, 4 | **0, 0, 0, 0** |

Two lines are missing below, that is the strip. And without the 4 points the panels of the program cover the edges, so no edge gets the mouse.

## The driver can do it

[edge-drag.c](edge-drag.c) with [edge-drag.py](edge-drag.py): a window is dragged by its 4 edges and 4 corners, with the frame of the system and with a frame of its own of 4, 0, 4, 4. Weston, x86_64 and i686, build of step 3: **8 of 8 right with both.**
So the fault is not in the way from the mouse to the compositor.

## Two wrong answers

[frame-state.c](frame-state.c) prints what a program is told. In Wine 11.23:

| Question | Wine | | Patch |
| --- | --- | --- | --- |
| SHAppBarMessage( ABM_GETSTATE ) | 3: the taskbar **hides itself** | a program leaves a line or two free then, or nobody could reach the taskbar | [explorer-taskbar-not-hidden](../../../patches/candidates/explorer-taskbar-not-hidden/README.md) |
| IsCompositionActive() | **no** | DwmIsCompositionEnabled() says yes. A program that draws its own frame does it differently without composition | [uxtheme-composition-active](../../../patches/candidates/uxtheme-composition-active/README.md) |

**That these are the reasons in AutoCAD is a hypothesis.** The answers are wrong in any case. step3-bar has the first patch, step3-frame both. `L4_TRACE=frame` counts whether the program asks at all.

Other differences that frame-state.c shows, not touched: the frame is 4 points wide, 8 in Windows (l4.sh sets `BorderWidth=5` for AutoCAD), DwmGetColorizationColor() isn't implemented, DWMWA_EXTENDED_FRAME_BOUNDS gives the whole window,
DwmDefWindowProc() does nothing, a maximized popup is higher than the screen.

Windows: [package](../windows-measure-frame-2026-12-27/README.md), not run yet.

## Open

- The left and upper edge with the build `acad`. The upper one has 0 points in Windows too, how it is dragged there isn't known.
- Inventor, 144 DPI.
