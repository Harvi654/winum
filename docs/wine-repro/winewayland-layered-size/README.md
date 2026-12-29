# A layered window whose size changes, or that is hidden

Inventor 2027, 2026-12-29: the edge of the model tree can't be taken with the mouse on step10. On step5, step7 and step8 only its upper part could, on Windows all of it (the maintainer's pictures and a video of the VM). **The part that worked is 128 points high in all three pictures**, measured in them: rows 146 to 273 or 102 to 229.
128 is the unit in which win32u makes the surface of a window larger.

layered-size.exe has 22 cases of a narrow layered window: its picture comes before or after a new size, while it is shown or hidden. It tells what is seen and where the window takes the mouse.

    x86_64-w64-mingw32-gcc -O2 -o layered-size64.exe layered-size.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 layered-size.py wine layered-size64.exe driven

On Windows: run-measure.bat, which writes result.txt.

## Wine, 2026-12-29, KWin 5.27.11, x86_64

The cases that matter here. "Takes the mouse" is at 5, 100, 300 and 580 of 600.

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

## What follows

- **Measured:** case 8 gives exactly what was seen in Inventor: 128 points on step8, and next to nothing on step10. The 128 points were the white that win32u fills a new surface with. win32u-layered-first-picture-v2 takes the white away, and with it the part that could be taken.
- **So the edge was never right.** It worked by accident in its upper part. step10 only shows it.
- **Hypothesis [?]:** that Inventor's edge is such a window, and that it does what case 8, 10 or 11 does. To be shown with

      export L4_TRACE=layers
      python3 docs/wine-repro/winewayland-inventor/layer-report.py LOG_DIRECTORY

- **Not known yet: what Windows does** in these cases. Until it is measured nothing is changed. Going back to the white would bring the flash and the lines back, and wouldn't make the edge right.
