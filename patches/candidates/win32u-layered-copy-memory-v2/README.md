# A layered window keeps its picture when the program is short of handles, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) in place of [version 1](../win32u-layered-copy-memory/README.md), which stays as it is in step25 and step26. Not in patches/series. The problem is described there.

## What was not right with version 1

R156 of the [review of step26](../../../docs/compatibility/review-step26.md). The copy compared only the number of bits of the two bitmaps, and emptied the new one first. Two bitmaps of 32 bits can have their colors in another order, and with another number of bits the picture was lost. Before our patch GDI converted it.

**Who makes the surfaces,** read in the source of 11.23 with this series:

| Surface | Format |
| --- | --- |
| winewayland.drv, offscreen, scaled | 32 bits, BI_RGB, top-down, always |
| **winex11.drv** | **that of the visual:** its number of bits, and BI_BITFIELDS if its masks are others |
| wineandroid.drv, winemac.drv | not looked at, this project doesn't build them |

So with Wayland the formats are always the same. In X11 a layered window gets the ARGB visual if there is one, which is 32 bits again. Where there is none the two can be different, when a window goes from the offscreen surface to one of the driver. **That was concluded, not run.**

## The fix

- The same number of bits above 8, the same compression, and the same masks: copied in memory. The stride comes from each bitmap, and only the smaller width and height are copied, so nothing outside is read. Two surfaces never share a bitmap: each makes its own.
- Anything else: nothing is changed by the first function, and GDI converts the picture as before our patch. That needs two DCs, so without handles the picture is lost there, with an ERR.

## Validation

| Level | |
| --- | --- |
| L0 | applies with --fuzz=0, the changed DLL builds here without a warning. The full build is step27 |
| L1 | **no test for Windows, and the reason:** what is corrected is a copy between two surfaces inside Wine. Windows has no such surfaces. From outside it can only be seen with all GDI handles of a process taken and a picture of the screen, which Wine's tests don't do. l3-only, the maintainer decides |
| L2 | not yet with this version. Run 53070043084 compares the series of step26, which has version 1 |
| L3 | layered-no-handles in Weston: right with 1 to 4 free handles, lost with 0, as version 1. ulw-failed: the same output as step26. layered-parts 54 of 54 (KWin). **A build that always takes the way for other formats:** ulw-failed and layered-parts 1 to 14 the same output; with 1 and 2 free handles it loses the picture, so the other way was really taken. All x86_64 |
| L4 | **right in Inventor (DirectX 12, then 11) and AutoCAD with step28,** KDE, kwin 6.8.4, radv, 2027-01-01 |

<!-- winum-test: l3-only: needs a picture of the screen and all GDI handles of a process -->

## Open

- The conversion between really different formats wasn't run.
- How long the picture of a layered window lives, N3, is another question and stays open.
