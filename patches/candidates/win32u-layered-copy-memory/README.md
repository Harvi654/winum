# A layered window keeps its picture when the program is short of handles

Status: **candidate**, waits for review. In step25 and step26, then replaced by [version 2](../win32u-layered-copy-memory-v2/README.md). Not in patches/series. Answers R129 of the [review of step16](../../../docs/compatibility/review-step16.md).

In plain words: a program may have 65 536 drawing objects. If it has used up nearly all, a transparent window (a menu, a shadow, a frame) could lose its picture when it was sized. The copy needs no such object anymore.

## The problem

copy_layered_surface() of win32u-ulw-keep-layered-surface (pull request 14, by krokosik) copies the picture with two DCs and doesn't look at the results of the GDI calls. clear_layered_surface() of [win32u-layered-first-picture-v2](../win32u-layered-first-picture-v2/README.md) neither.

**Measured** with [layered-no-handles](../../../docs/wine-repro/win32u-layered-no-handles/README.md), Weston 13, x86_64, 2026-12-31. A layered window is made larger, then a corner of it is drawn again:

| Free GDI handles | Wine 11.23 | step24's code | with the patch |
| --- | --- | --- | --- |
| all, and 3 to 8 | picture lost, white | right | right |
| **1, 2** | lost, white | **lost, nothing is seen** | right |
| 0 | lost, white | lost | lost |

Wine 11.23 always loses it, that is what krokosik's patch corrects.

## The fix

Copy in the memory of the two bitmaps. No DC, no selecting, nothing that can fail for want of a handle. With 0 free handles the new surface itself can't be made. That is the code of Wine, and it is the same in both.

## Validation

| Level | |
| --- | --- |
| L0 | applies with --fuzz=0, the changed DLL builds here without a warning. The full build is step25, run 53054784266, both architectures |
| L1 | not measured. What Windows does without handles isn't known. The patch makes the case the same as with handles |
| L2 | user32 win, KWin, three rounds: the same 15 failures as without the patch. In the first round there were 3 more, about the place of the mouse (win.c:11516, 11520, 11524). They didn't come back in the other two, their cause isn't known |
| L3 | the table. layered-parts 54 of 54 cases with the same result as before, layered-steps 15 of 15 pictures the same to the pixel, layered-white (update, grow) as before, all KWin |
| L4 | **right in Inventor and AutoCAD with step26,** KDE, kwin 6.8.4, radv, 2027-01-01. Nothing was tried for this fault alone |

<!-- winum-test: l3-only: needs a picture of the screen and all GDI handles of a process -->

## Open

- No program is known to run into it. It was found by reading.
- How long the picture of a layered window lives, N3, is another question and stays open.
- winex11 uses the same code and was not run.
