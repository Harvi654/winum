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

On Windows: run-measure.bat of the package windows-measure-parts, about seven minutes, with [first-show](../win32u-first-show/README.md) and [last-move](../server-last-mousemove/README.md). A slow machine gets run-quick.bat, with the cases for narrow windows only.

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

## Windows 11, 2026-12-29

[result-windows11.txt](result-windows11.txt), offline VM, all 54 cases, 64 and 32 bit. What is seen is the same in both. In 16 places one of the two runs has no mouse message where the other has one, in different cases each time. The program waits 40 ms there. Taken as heard if one of the two heard it.

**Cases 1 to 24 and 28 to 30, all narrow windows, parts and regions: the same as Wine with win32u-narrow-shape, in what is seen and in the mouse.** 25 and 26 too, 27 but for one step of color.

What is different from Wine (KWin 5.27.11):

| Case | Windows 11 | Wine |
| --- | --- | --- |
| 31, a picture without a size after the window was made larger | the picture of 10 stays the size, 10 rows | 600 rows |
| 36, 42, hidden and shown | the picture is there | nothing |
| 39, SetLayeredWindowAttributes after a picture | nothing is seen, the mouse is heard | the picture stays |
| 40, not layered and layered again | the picture is there | nothing |
| 43, 200 to 127 high and back | all 200 | the last part is gone |
| 45, 46, from the DC of a window | the picture | nothing |
| 47, layered, never a picture | nothing is seen, **the mouse is heard** | not heard |
| 38, 48 to 51, 53, 54, alpha for the whole window | is seen. With 3 of 3 and with 0 the mouse goes through | not seen, KWin 5.27 has no wp_alpha_modifier |

All but the last row belong to N3, R109, after the stable 11.23.

**Windows 10: not complete, twice.** The program was very slow, and after case 2 its windows were gone (error 1400), so only cases 1 and 2 count: the picture is seen in full, 1 and 2 wide. No mouse message was heard in them. Why is not known **[?]**. The program now says INVALID when a window is closed, and how long each case takes.

**Windows 10, 2026-12-30, complete** for the cases of the short package: 1 to 9, 13, 17 to 21, 29 and 30, 64 and 32 bit. What is seen is the same as on Windows 11 and in Wine with win32u-narrow-shape. [Results](../windows-measure-quick-2026-12-30/README.md#results-2026-12-30).
