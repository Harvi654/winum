# UpdateLayeredWindow() with a source that can't be used, and from several threads

R116 and R117 of the [review of step15](../../compatibility/review-step15.md).

    x86_64-w64-mingw32-gcc -O2 -Wall -o ulw-failed.exe ulw-failed.c -lgdi32
    x86_64-w64-mingw32-gcc -O2 -Wall -o ulw-threads.exe ulw-threads.c -lgdi32
    ulw-failed.exe windows                                                          on Windows
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 ulw-failed.py wine ulw-failed.exe   on Wayland
    WINEDEBUG=warn+bitmap wine ulw-threads.exe 10 3

## ulw-failed

A red window of 100x100. One more call puts it 20 to the right and down, makes it 140x120 and gives another source, green on the left and blue on the right. Eighteen sources. 2026-12-30, KWin 5.27.11, x86_64. i686 in Weston the same for step16. Windows is below.

| | step15 | step16 |
| --- | --- | --- |
| 1 a DC that was deleted | FALSE, **the window is at the new place, 140x120, and nothing is seen** | FALSE, at the old place, 100x100, red |
| 2 a bitmap in place of a DC | the same | the same, error 6 |
| 3 the DC of a window that is gone | the same | the same |
| 6 a source of 60x60, 7 and 8 places outside of the source, 14 a mirrored source | FALSE, at the new place, nothing is seen | the same as step15 |
| 11 a dirty part outside of the window | FALSE, nothing changed | the same |
| the others | TRUE | the same |

Case 17, the DC of a window, shows gray: the source window has the gray background of the test.

2026-12-31, with [win32u-layered-empty-part](../../../patches/candidates/win32u-layered-empty-part/README.md): 11 is TRUE and nothing changes, as on Windows. New, and **the same on Windows 10 and 11:** 18, as 11 and moved (TRUE, at the new place, the old picture), 19, as 11 and larger (TRUE, 140x120, nothing is seen), 20, as 11 from the DC of a window (TRUE, nothing changes). step16 does the same in them and returns FALSE.

## ulw-threads

Several threads call UpdateLayeredWindow() for one window with sizes that need a new surface, and one uses SetWindowPos().

| | Result |
| --- | --- |
| Wine 11.23 without patches, step10, step15 | **the program hangs.** A thread waits for the lock of the list of surfaces that it has itself, after a crash in register_window_surface() |
| with [win32u-surface-list-order](../../../patches/candidates/win32u-surface-list-order/README.md) | no hang |
| that, without win32u-layered-copy-dc, and a wait of 2 ms where the DC is deleted | 14 of 5673 calls failed, "Bitmap already selected in another DC" 14 times |
| both, step16 | 0 of 9048 (x86_64) and 0 of 8789 (i686) |

## Windows 10 and 11, 2026-12-30

64 and 32 bit, all four runs are the same, [results](../windows-measure-quick-2026-12-30/README.md#results-2026-12-30).

| Case | Windows | step16 |
| --- | --- | --- |
| **1, 2, 3, no usable DC** | **FALSE, place, size and picture stay** | **the same.** The error is 31, ours is 1400 or 6 |
| 0, 5, 9, 10, 12, 13, 15 | | the same |
| 4 no source, but a size | FALSE, error 31, nothing changes | TRUE, moved and made larger, with the old picture |
| 6 a source of 60x60, 7 and 8 places outside of the source | **TRUE**, new place and size, **the old picture stays**, the rest is transparent. In 7 the part that the source has isn't taken either | FALSE, new place and size, **nothing is seen** |
| 11 a dirty part outside of the window | TRUE, nothing changes | FALSE, nothing changes |
| 14 a mirrored source | TRUE, drawn as if it weren't mirrored | FALSE, new place, nothing is seen |
| 16 a size of 0x0 | FALSE, error 31, the window has its size and **isn't seen anymore** | FALSE, error 87, nothing changes |
| 17 the DC of a window | light gray, f0f0f0 | the gray of the test's window. Where the light gray comes from isn't known **[?]** |

So version 2 of the patch does what Windows does in the cases that it is for. The other differences are Wine 11.23's own, not from our patches. No program is known to need them, so they aren't changed before the stable 11.23.
