# UpdateLayeredWindow() with a source that can't be used, and from several threads

R116 and R117 of the [review of step15](../../compatibility/review-step15.md).

    x86_64-w64-mingw32-gcc -O2 -Wall -o ulw-failed.exe ulw-failed.c -lgdi32
    x86_64-w64-mingw32-gcc -O2 -Wall -o ulw-threads.exe ulw-threads.c -lgdi32
    ulw-failed.exe windows                                                          on Windows
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 ulw-failed.py wine ulw-failed.exe   on Wayland
    WINEDEBUG=warn+bitmap wine ulw-threads.exe 10 3

## ulw-failed

A red window of 100x100. One more call puts it 20 to the right and down, makes it 140x120 and gives another source, green on the left and blue on the right. Eighteen sources. 2026-12-30, KWin 5.27.11, x86_64. i686 in Weston the same for step16. **Windows isn't measured yet**, so nothing is judged.

| | step15 | step16 |
| --- | --- | --- |
| 1 a DC that was deleted | FALSE, **the window is at the new place, 140x120, and nothing is seen** | FALSE, at the old place, 100x100, red |
| 2 a bitmap in place of a DC | the same | the same, error 6 |
| 3 the DC of a window that is gone | the same | the same |
| 6 a source of 60x60, 7 and 8 places outside of the source, 14 a mirrored source | FALSE, at the new place, nothing is seen | the same as step15, waits for Windows |
| 11 a dirty part outside of the window | FALSE, nothing changed | the same |
| the others | TRUE | the same |

Case 17, the DC of a window, shows gray: the source window has the gray background of the test.

## ulw-threads

Several threads call UpdateLayeredWindow() for one window with sizes that need a new surface, and one uses SetWindowPos().

| | Result |
| --- | --- |
| Wine 11.23 without patches, step10, step15 | **the program hangs.** A thread waits for the lock of the list of surfaces that it has itself, after a crash in register_window_surface() |
| with [win32u-surface-list-order](../../../patches/candidates/win32u-surface-list-order/README.md) | no hang |
| that, without win32u-layered-copy-dc, and a wait of 2 ms where the DC is deleted | 14 of 5673 calls failed, "Bitmap already selected in another DC" 14 times |
| both, step16 | 0 of 9048 (x86_64) and 0 of 8789 (i686) |
