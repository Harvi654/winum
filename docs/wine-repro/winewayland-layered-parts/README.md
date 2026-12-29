# Parts of a layered window: what is seen, and where it takes the mouse

For R104, R109 and R112 of the [review of step10](../../compatibility/review-step10.md). It goes on from [layered-size](../winewayland-layered-size/README.md), whose 22 cases are 12 wide and didn't find the [fault with narrow windows](../../../patches/candidates/win32u-narrow-shape/README.md).

| Cases | |
| --- | --- |
| 1 to 12 | 1 to 17 wide, picture of 3, made 600 high, picture of 600, as Inventor does it |
| 13 | twice there and back |
| 14 to 16 | 127, 128 and 129 high, at the border of what win32u allocates |
| 17 to 24 | 200 wide, only a narrow part is dirty |
| 25 to 28 | the picture has alpha 0, 1, 3, 255 |
| 29, 30 | with a region |
| 31 to 44, 47 | how long a picture lives: hidden, sized, other calls (R109) |
| 45, 46 | the source is the DC of a window (R94) |
| 48 to 54 | alpha of the picture together with one for the whole window |

Each point is `x,y`, what is seen (g green, - the window below, ? another color), and 1 if the window itself got WM_MOUSEMOVE for exactly this point. Nothing is judged. All return values are printed.

    x86_64-w64-mingw32-gcc -O2 -Wall -o layered-parts.exe layered-parts.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 layered-parts.py wine layered-parts.exe driven

On Windows: run-measure.bat of the package windows-measure-parts, about seven minutes, with [first-show](../win32u-first-show/README.md) and [last-move](../server-last-mousemove/README.md). **Not measured on Windows yet.**

## Wine, KWin 5.27.11, x86_64, 2026-12-29

step10, against step10 with the corrections of the review. Only what differs, all other lines are the same:

| Case | step10 | corrected |
| --- | --- | --- |
| 1 to 8, 1 to 8 wide | only the first 3 rows | all 600 |
| 13 to 16 | only a part | all |
| 17 to 21 and 23, a part that lies inside of 8 points | nothing | the part |
| 26 to 28 | only the first 3 rows | all |
| 29, 30, a region inside of 8 points | nothing | the region |

- 9 wide and more is right in both.
- Case 22, 7 to 9, was right in both: it goes over a border of 8.
- Cases 53 and 54, alpha 1 and 0 for the whole window: the green is seen in full. KWin 5.27 has no wp_alpha_modifier, so the driver can't tell it. Not run with a compositor that has it.
- In some runs a single point missed its mouse message, in step10 and later. It isn't the driver: [the server loses it](../../../patches/candidates/server-keep-last-mouse-message/README.md).
