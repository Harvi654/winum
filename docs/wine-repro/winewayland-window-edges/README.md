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

**The strip: confirmed, 2026-12-27.** AutoCAD, the maintainer's KDE: the strip at the bottom is gone with step3-bar, which has only the first patch more than step3. **The edges: not confirmed.** They still can't be dragged, with neither
build. The answer about the composition is right now, but it isn't what AutoCAD's frame depends on, or not alone.

## Windows

[Windows 10 and 11](../windows-measure-frame-2026-12-27/README.md), at 96 DPI:

| | Windows 10 and 11 | Wine 11.23 | |
| --- | --- | --- | --- |
| ABM_GETSTATE | **0** | 3 | corrected |
| IsCompositionActive() | yes, the last error isn't touched | no, error 120 | corrected |
| DwmGetColorizationColor() | succeeds, opaque | E_NOTIMPL | open |
| frame, program made for Windows XP | SM_CXFRAME 8, padding 0 | 4 and 0 | l4.sh sets 8 for AutoCAD |
| frame, program made for Windows 7 | SM_CXFRAME 4, padding **4** | 4 and 0 | on trial, see below |
| DWMWA_EXTENDED_FRAME_BOUNDS, restored | 7, 0, 7, 7 inside of the window | the whole window | open |
| taskbar | 40 high, or 32 | 1 high | open |
| edges of a window whose client area is the whole window | client everywhere | the same | |

The last row matters: Windows doesn't make edges by itself for a window without a frame. So the 4 points that AutoCAD has on Windows come from its own calculation.

## The graphics beside their place

Seen in the same runs: a white strip at the right, or the whole Start page moved to the right by 8 points and white above it.

[frame-switch.c](frame-switch.c) with [frame-switch.py](frame-switch.py): a window with its own frame is maximized and restored, a child with OpenGL either draws all the time or stands still. BorderWidth 5, so 8 points. States that are wrong:

| | draws | stands still |
| --- | --- | --- |
| step3 | 0 of 10 | **6 of 10**, by 8 points to the right when maximized, by 4 to the left when restored with a frame of 4 |
| with [winewayland-crop-moves-clients](../../../patches/candidates/winewayland-crop-moves-clients/README.md) | 0 of 10 | 0 of 10 |

**[?]** That the pictures from AutoCAD are this. The distance and the kind of content fit. The ribbon that was missing in one of them is not explained by it.

## What AutoCAD asks

`L4_TRACE=frame` with [frame-report.py](frame-report.py): from Wine's `+relay`, limited to 24 entries of functions of Windows, for the program only. It prints which of them were called while WM_NCCALCSIZE was handled, what they returned, what WM_NCHITTEST answered,
and whether a click on an edge became WM_SYSCOMMAND. Tried with edge-drag.exe. The maintainer saw the cursor change at a few places, with no effect of dragging: the last part is for that.

**AutoCAD, 2026-12-27, step3-frame.** Its main window, 482 times WM_NCCALCSIZE:

| | calls |
| --- | --- |
| restored, 477 times | IsZoomed(), SystemParametersInfoW( SPI_GETNONCLIENTMETRICS ), GetSystemMetrics( SM_CYCAPTION ) |
| maximized, 3 times | IsZoomed(), GetMonitorInfoW(), SHAppBarMessage( ABM_GETSTATE ), and the same |

- So the strip did depend on ABM_GETSTATE, and only the maximized window asks for it.
- Nothing of dwmapi, and not IsCompositionActive(). The patch for that one doesn't matter for AutoCAD's frame.
- WM_NCHITTEST of the main window: client, 94 times, never an edge. No WM_NCLBUTTONDOWN. As its children cover it, as was known.
- WM_SYSCOMMAND SC_SIZE for the **upper** edge came 8 times, and the window was resized, the maintainer says. That is a child window that has this edge itself, and it explains why Windows has 0 points there.

**The conclusion:** the numbers of SPI_GETNONCLIENTMETRICS are the only ones that can make 4 points out of nothing here. Windows has iPaddedBorderWidth 4, Wine 0 with any setting. [win32u-padded-border](../../../patches/candidates/win32u-padded-border/README.md), build step3-edge.

## Three edges are left, 2026-12-28

step3-edge in AutoCAD, the maintainer's KDE: the right and the lower edge and three corners can be dragged. **The left edge, the left upper corner and the upper edge can't.** So the padding was the right number.

A video shows why the others don't: the crosshair of AutoCAD stops 7 to 8 points before the edge of the window, while the mouse goes on. For Wine the window is at -8, -8, where it was while maximized, and the server holds the pointer at 0.
edge-drag.exe with the window at -8, -8 and `asked` fails for the same three, Weston, x86_64. [winewayland-window-on-screen](../../../patches/candidates/winewayland-window-on-screen/README.md) corrects it, in build step4. **2026-12-28, AutoCAD with step4: all edges and corners work.**

`standard -8 -8` stops at the fifth case: the pointer that is held at 0 hits the icon of the window, and a menu opens.

The same video shows graphics that stand out of the window while it is resized: [ancestor-clip](../winewayland-ancestor-clip/README.md).

## Open

- After a window was dragged, the left button stayed pressed for Wine: [winewayland-release-after-drag](../../../patches/candidates/winewayland-release-after-drag/README.md), in step5.
- Inventor: one click near an edge is needed before the cursor for dragging appears.
- While the window is dragged, only its inside is drawn again (step4, the maintainer). Nothing outside of it.

- The first run of the day wrote 4413 lines `d3d12_command_allocator_Release` from vkd3d-proton, no other run did.
- An owned window without a surface of its own on the desktop (a palette, a shadow) gets its place from the same part of its owner. Whether it stays behind too isn't measured.
- After maximizing, a white area is seen for a moment.
- Inventor, 144 DPI.

## Twelfth review, 2026-12-28: when is a window moved on the screen?

[on-screen.c](on-screen.c) with [on-screen.py](on-screen.py), R82. The window hangs 60 points out of the screen on the left. The pointer goes over that part while the program is busy, and is somewhere else, or holds a button, when the program gets to its messages. Or the program doesn't let its window be moved. **step5 3 of 8 right, step6 8 of 8**, x86_64 and i686. [winewayland-window-on-screen-v2](../../../patches/candidates/winewayland-window-on-screen-v2/README.md) has the table.

    x86_64-w64-mingw32-gcc -O2 -Wall -o on-screen.exe on-screen.c -lgdi32
    DISPLAY=:N python3 on-screen.py wine on-screen.exe

edge-drag with `asked` needs a program made for Windows 6.0 (`-Wl,--major-subsystem-version=6,--minor-subsystem-version=0`), an older one is told no padding and can't be dragged at all. 7 of 8 with step5 and step6, x86_64 and step6 i686; the upper edge has no padding there.

**2026-12-29, R101:** a ninth case, the left button is held, the right one is pressed and released. step10 moved the window, 8 of 9. With the buttons counted one by one 9 of 9, x86_64 and i686.
