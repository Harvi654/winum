# resize.c: a frame drawn before its window changed

Draws a frame of four colors, then moves, shows, enlarges or shrinks the window, then swaps. Prints the colors of
the front buffer and of the screen, seen from the top left corner. Results are in
[win32u-gl-resize-keeps-frame](../../../patches/candidates/win32u-gl-resize-keeps-frame/README.md).

    x86_64-w64-mingw32-gcc -O2 -o resize.exe resize.c -lopengl32 -lgdi32
    resize.exe            the window is inside of a window of another process
    resize.exe local      in the same process
    resize.exe samples    four samples a pixel
    resize.exe formats    all kinds of pixel formats, compared with the same frame without a change of the size
    resize.exe race       the size changes all the time, 8 seconds

On Windows run `resize.exe`, `resize.exe local` and both with `formats`. The screen colors count there; reading the front
buffer is not reliable on every driver. With the Wayland driver the screen can't be read (`ffffffff`).
Measured on [Windows 10 and 11](../windows-measure-2026-12-26/README.md) without a graphics driver, except `formats`.
