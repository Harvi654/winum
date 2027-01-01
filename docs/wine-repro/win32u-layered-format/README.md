# A layered window gets a surface with another pixel format (R165)

[layered-format.c](layered-format.c) draws a layered window once, with a red, a green, a blue and a white square. Then it changes the mode of the screen and the size of the window three times and draws nothing. Wine copies the picture to a new surface each time. [layered-format.py](layered-format.py) looks for the four squares.

    x86_64-w64-mingw32-gcc -O2 -Wall -o layered-format.exe layered-format.c -lgdi32
    Xvfb :50 -screen 0 1280x800x16 -extension Composite -extension RENDER &      no visual with alpha, so the surface of the driver is RGB565
    wine reg add 'HKCU\Software\Wine\X11 Driver' /v EmulateModeset /d Y
    DISPLAY=:50 ./layered-format.py wine layered-format.exe

Not for Windows, it changes the mode.

## Results, 2027-01-01, x86_64

| | Wine 11.23 | step31 |
| --- | --- | --- |
| X11, 24 bits | **the picture is lost** at the first change | 5 of 5 |
| X11, 16 bits | not run | 5 of 5 |
| X11, 16 bits without alpha: **RGB565 to 32 bits and back** | lost | 5 of 5 |
| KWin 5.27.11 and Weston 13 | lost | 4 of 5, see below. step30 the same |

In the third line the picture really was converted by GDI, twice: a build that says so was used to see that. In the others the formats are the same and it is copied.

With a surface that was made RGB565 by force under Wayland, the window was gone after the second conversion: that format has no alpha, and a window with alpha then has 0 everywhere. This doesn't happen in Wine, as the formats only differ where there is no alpha.

If no device context can be made for the conversion, the picture is lost, with an ERR. That is so since [win32u-layered-copy-memory-v2](../../../patches/candidates/win32u-layered-copy-memory-v2/README.md), and Wine 11.23 lost it too. Not reproduced with different formats.

## Open

**The window is cut off after the first change, Wayland only.** The picture is scaled, but only as much of it is shown as the window was large before. The log shows why: the new surface is flushed when the picture is copied, and the driver learns the new size after that. Nothing is flushed then, so the size is always the one of the change before. It is right again when the program draws. Wine 11.23 shows nothing at all there.
