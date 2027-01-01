# A transparent window is cut off after a change of the screen mode

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step32, not in patches/series. Goes on top of [win32u-layered-copy-memory-v2](../win32u-layered-copy-memory-v2/README.md).

In plain words: when a transparent window changes its size, Wine copies its picture to a new sheet. The sheet was sent to the desktop before the new size was written down, so the desktop cut it to the old size. Now the size comes first.

## The problem

Found with [layered-format](../../../docs/wine-repro/win32u-layered-format/README.md#cut-off-after-the-change) for R165. A program draws a layered window once. Then the mode of the screen and the size of the window change. Wine copies the picture, because Windows doesn't ask the program to draw it again.

apply_window_pos() gives the window its new surface, and update_surface_region() flushes it there. pWindowPosChanged() comes after that. winewayland sends the picture with the size that it knows, which is the old one. Nothing is flushed later, so it stayed cut off until the program drew again.

## The fix

apply_window_pos() holds the flush of a layered window back when its surface is replaced, and does it after pWindowPosChanged(). It is not one flush more, it is the same one later. Windows without transparency draw again, and nothing changes for them. If the surface stays the same nothing changes either.

NtUserUpdateLayeredWindow() has done the same since [win32u-layered-first-picture-v2](../win32u-layered-first-picture-v2/README.md), for the picture that it draws. That stays: it also covers a surface that isn't replaced, and the alpha of the window, which is set after the size. Its list of changes is empty while apply_window_pos() runs, so the two don't flush twice.

If the window has a region (SetWindowRgn), the region still flushes the new surface early. The flush at the end sends the whole picture again with the right size. **[?]** Read, not measured.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure: it is about the order of two steps inside Wine. That the picture stays is known from [layered-copy](../win32u-layered-copy-memory/README.md) |
| L2 | user32 win and msg: the same 18 and 59 failures as step31, KWin 5.27, x86_64 |
| L3 | layered-format: **step31 4 of 5, now 5 of 5,** KWin x86_64, Weston x86_64 and i686; X11 as before 5 of 5. With only the mode changed 5 of 5 before and after, KWin and Weston. Without a fault: layered-target (KWin), mode-flush (KWin x86_64, Weston i686), layered-parts 1 to 54, ulw-failed, popup-place as step31 |
| L4 | waits |

<!-- winum-test: l3-only: the order of a flush and the driver's size, Windows has neither; the test is layered-format -->
