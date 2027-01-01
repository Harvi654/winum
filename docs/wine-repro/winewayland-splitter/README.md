# A border between two panes is dragged

Inventor 2027 on step10, 2026-12-29, DirectX 11 and 12: the edge of the model tree on the left can't be taken with the mouse any more. On step5, step7 and step8 it could, but only its upper 128 points. The reason is a layered window 5 points wide, see [layered-size](../winewayland-layered-size/README.md).

splitter.exe has a border in eight ways: drawn by the main window, a child window, a child window that clips the mouse, a pane with a sizing frame, a child window with a layered picture that is moved, and one next to a static control.

    x86_64-w64-mingw32-gcc -O2 -o splitter.exe splitter.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 splitter.py wine splitter.exe

**step5, step7 and step10 have all six right** (KWin 5.27.11, x86_64, 2026-12-29). So it isn't an ordinary border that fails.

**2026-12-29, R105.** The program now also judges the messages, not only where the border ends, and has an exit code. splitter.py is INVALID if a way is missing. New is the seventh way, mode 6: a layered window 5 points wide lies on the border, made 5x3 with a picture and then as high as the pane with a second one, as Inventor does it.

| | step10 | with [win32u-narrow-shape](../../../patches/candidates/win32u-narrow-shape/README.md) and the other corrections |
| --- | --- | --- |
| modes 0 to 5 | right | right |
| mode 6 | **wrong:** no message of the mouse at all | right, 300 to 450 |

This is the fault that the maintainer saw in Inventor, without Inventor.

**2026-12-30, on Weston 13 too, and mode 7.** Mode 7 is mode 6 with a slow program that moves the border by what the message says. `far` is how far the border went too far. Asked for is 450:

| | step13, KWin 5.27.11 | step13, Weston 13 | with [winewayland-drag-outside](../../../patches/candidates/winewayland-drag-outside/README.md), both |
| --- | --- | --- | --- |
| modes 0 to 5 | right | right | right |
| mode 6 | right | **360** | 450 |
| mode 7 | not run | **320,** 2 points a step | 450 |

So one compositor isn't enough for drags: KWin 5.27.11 hides this fault.

**2026-12-31, the other way round.** KWin 5.27.11, x86_64: step19 has all eight right. step20 and step21 have modes 6 and 7 **wrong**, the border stays at 300. winewayland-lost-release released the button when the pointer went from the layered window to the one below. Weston sends no leave there. Right again with version 3 and [version 4](../../../patches/candidates/winewayland-lost-release-v4/README.md), step24: 8 of 8 in KWin (x86_64 and i686) and Weston. labwc 0.20.3 has all eight right with step21 already, it sends no leave either. In sway 1.12 there is no result, the clicks went beside the border.

## sway doesn't maximize, 2027-01-01

In sway all eight are wrong with our builds, seen in the runs with step23, step24 and step26 (sway 1.12), and until now only noted as "clicked beside the border". sway 1.9 here, x86_64, the code of step26. Borders that are right:

| | the mouse where the program says | moved by the width of the frame, SPLITTER_SHIFT |
| --- | --- | --- |
| Wine 11.23, tiled | 3 of 8 | 5 of 8, by 4: all but 3, 6, 7 |
| step26's code, tiled | **0 of 8** | 5 of 8, by 8: all but 4, 6, 7. The same in three runs |
| step26's code, KWin 5.27.11 | 8 of 8 | - |

- **Seen:** the program asks for a maximized window, and sway sends a configure without that state, and with the size of the screen. Wine makes the window larger than the screen by its frame, as on Windows, and the frame isn't cut off. The contents lie lower and more to the right than the program believes, by 4 in vanilla and by 8 with us, since our frame has the width that Windows has. At the right and the bottom as much is missing twice. The mouse hits what is seen, so a user isn't wrong by it, but sees the frame and misses the edge.
- **Seen:** Wine confines the mouse to the screen there, in vanilla too. In KWin it doesn't. In the drags that fail sway sends relative motions, and no position. With mode 4 that is so as soon as a subsurface lies below the mouse.
- **[?]** That sway doesn't move a confined pointer over a subsurface of the window. That Wine takes the window for a fullscreen one, as it isn't told that it is maximized. Why mode 4 is right in vanilla: it has no confinement at that moment, the reason wasn't looked for.
- **Measured step by step later on 2027-01-01** with [max-place](../winewayland-max-place/README.md), next to KWin, Weston and labwc.
- **Open, nothing is changed for it.** In the container sway shows the window floating, and the mouse was 197 points beside. Hyprland wasn't measured.
