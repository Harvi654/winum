# A layered window whose size changes, or that is hidden

Inventor 2027, 2026-12-29: the edge of the model tree can't be taken with the mouse on step10. On step5, step7 and step8 only its upper part could, on Windows all of it (the maintainer's pictures and a video of the VM). The part that worked is 128 points high in all three pictures: rows 146 to 273 or 102 to 229.
128 is the unit in which win32u makes the surface of a window larger.

**The cause was found the same day:** the window is 5 points wide, and Wine loses the shape of a layered window that is up to 8 wide. [win32u-narrow-shape](../../../patches/candidates/win32u-narrow-shape/README.md) is a proposal, in no build yet.

## What Inventor does

Traced on step10 by the maintainer with `L4_TRACE=layers` and layer-report.py:

1. A layered window is created, 5x3 at -1,-1, shown, and gets a picture of 5x3.
2. It is moved to the edge, 241,145, and made 5x872.
3. It gets a picture of 5x872, twice. At the end it is hidden.

So the first idea, a window that gets its size while it is hidden and no new picture (case 8), was **wrong**. Inventor does give a new picture.

## Why nothing of it is seen

- A window 12 wide shows the new picture (case 3), so the 22 cases didn't find it. The same test 5 and 8 wide fails, 9 wide works.
- The calls and the drawing are the same for 8 and 9 (trace of win32u). The difference is in the shape: set_surface_shape_rect() combines two masks wrongly if a rectangle lies inside of one byte, which is 8 points. The points that weren't visible before stay invisible.
- step5 to step8 showed 128 points because a new surface was white and so counted as drawn. Since step9 it is transparent. The fault is in Wine 11.23 and is older than our patches.

| Picture 10, sized to 600, picture 600 (case 3), KWin | step8 | step10 | step10 with the proposal |
| --- | --- | --- | --- |
| 5 wide | 128 | not run | 600 |
| 8 wide | not run | 10 | 600 |
| 9 wide | not run | 600 | not run |
| 12 wide | 600 | 600 | 600 |

wpf-edge/ is a real WPF program (.NET 10) with a transparent window that does the three steps above. 5x3, then 5x600, at 144 dpi: step8 128, step10 nothing, step10 with the proposal all 600, drawn and with the mouse. That Inventor's window is made with WPF is a guess from its styles **[?]**, the fault doesn't depend on it.

    gcc -fsanitize=address,undefined -o shape-rect shape-rect.c && ./shape-rect
    dotnet publish -c Release -o out          # in wpf-edge, a copy outside of the repository
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 wpf-edge.py /tmp wine out/wpfedge.exe FILE

## The 22 cases

layered-size.exe has 22 cases of a narrow layered window: its picture comes before or after a new size, while it is shown or hidden. It tells what is seen and where the window takes the mouse.

    x86_64-w64-mingw32-gcc -O2 -o layered-size64.exe layered-size.c -lgdi32     # -DWIDTH=5 for a narrow one
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 layered-size.py wine layered-size64.exe driven

On Windows: run-measure.bat, which writes result.txt.

### Wine, 2026-12-29, KWin 5.27.11, x86_64, 12 wide

"Takes the mouse" is at 5, 100, 300 and 580 of 600.

| | Case | step8 | step10 |
| --- | --- | --- | --- |
| 1 | picture 600, window 600 | all of it | all of it |
| 2 | picture 10, sized to 600 | 10 | 10 |
| **8** | **hidden: picture 10, sized to 600, then shown** | **128:** the picture, and white from 10 to 128 | **10** |
| 17 | the same, sized and shown at once | 128 | 10 |
| 10 | picture 600, hidden, shown | **nothing** | **nothing** |
| 11 | picture 10, hidden, sized, shown | nothing | nothing |
| 13 | picture 300, sized to 600 | 300 | 300 |
| 16 | picture 600, only 10 of it dirty | 600, white from 10 on | 10 |
| 20 | hidden: picture 600, sized to 10 and back, then shown | 128 | 128 |
| 18, 21 | a new picture after the new size | all of it | all of it |

### Windows 10 (19045) and 11 (26300), and where Wine differs

[result-windows10.txt](result-windows10.txt), [result-windows11.txt](result-windows11.txt), 2026-12-29. x86_64 and i686, all four runs are the same. Cases 1, 2, 6, 7, 8, 9, 13, 16 and 17 are the same on step10.

| | Case | Windows | step10 |
| --- | --- | --- | --- |
| 10 | picture 600, hidden, shown | **all of it stays** | **nothing** |
| 11 | picture 10, hidden, sized, shown | 10 | **nothing** |
| 19 | 600, sized to 10 and back, shown | 600 | 10 |
| 20 | the same, hidden | 600 | 128 |
| 12 | picture 600, sized to 500 | shows 500 | shows 600, mouse in 500 |
| 3, 18, 21 | picture 10, sized to 600, picture 600 but no size given | 10 | 600 |
| 14 | the whole picture with alpha 3 | nearly invisible, the mouse where the alpha of the point isn't 0 | opaque, the mouse everywhere |
| 15 | no picture, only alpha | nothing, no mouse | takes the mouse |
| 22 | never a picture | invisible, **takes the mouse** | no mouse |
| 4, 5 | a bitmap of 10 for a size of 600 | returns 1, shows nothing | returns 0, shows nothing |

On Windows the picture has a size of its own, which only UpdateLayeredWindow() with a size changes. Hiding and sizing the window don't change it, the window only cuts it off. In Wine the picture is a part of the window's surface and goes with it.

**None of these differences is the reason for Inventor's edge.** They are defects of their own, 10 and 11 the most visible ones: a layered window that is hidden and shown again is empty. That a program needs them isn't known.

Case 8 is 10 on Windows, as on step10. So the white 128 points of step8 were wrong, and win32u-layered-first-picture-v2 is right to take them away.

## Not run

Windows with a window 5 wide, and with a second, larger picture that gives its size (cases 3, 18 and 21 give none). winex11, a window that Wine scales for its DPI.

## Corrected on 2026-12-29, R112 and R113

- Case 21 printed the result of its first picture only. Now "ret" is 1 if every picture of a case was taken. The result files of Windows are from before.
- A mouse message at the neighbouring point counted as well. Now it has to be exactly the point. The middle was looked at in column 402 for every width, now it is LEFT + WIDTH / 2.
- layered-size.py is INVALID if one of the 22 cases is missing. With the corrections of the review it has all 22, KWin 5.27.11. Single points missed their message in some runs, in every build. The program waits longer now, and they still did: [the server loses the last move](../../../patches/candidates/server-keep-last-mouse-message/README.md). With that corrected all are there, also with three programs at once.
- wpf-edge.py writes to a new directory each time, keeps all pictures, and is INVALID without its four places, END and exit code 0. 144 dpi: step10 nothing and mouse 0000, corrected all 600 and 1111.

      DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 wpf-edge.py /tmp wine out/wpfedge.exe FILE

- More widths, parts, regions and alpha are in [layered-parts](../winewayland-layered-parts/README.md).
