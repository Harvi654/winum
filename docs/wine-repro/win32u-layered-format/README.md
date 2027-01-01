# A layered window gets a surface with another pixel format (R165)

[layered-format.c](layered-format.c) draws a layered window once, with a red, a green, a blue and a white square. Then it changes the mode of the screen and the size of the window three times and draws nothing. Wine copies the picture to a new surface each time. [layered-format.py](layered-format.py) looks for the four squares.

    x86_64-w64-mingw32-gcc -O2 -Wall -o layered-format.exe layered-format.c -lgdi32
    Xvfb :50 -screen 0 1280x800x16 -extension Composite -extension RENDER &      no visual with alpha, so the surface of the driver is RGB565
    wine reg add 'HKCU\Software\Wine\X11 Driver' /v EmulateModeset /d Y
    DISPLAY=:50 ./layered-format.py wine layered-format.exe

Not for Windows, it changes the mode. [layered-change.c](layered-change.c) doesn't, see [below](#three-changes-at-once).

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

## Cut off after the change

**Wayland only, in step30 and step31.** The picture was scaled, but only as much of it was shown as the window was large before. The log showed why: the new surface was flushed when it was given to the window, and the driver learned the new size after that. Nothing was flushed then, so the size was always the one of the change before. It was right again when the program drew. Wine 11.23 shows nothing at all there.

Corrected by [win32u-layered-flush-order](../../../patches/candidates/win32u-layered-flush-order/README.md), 2027-01-01:

| | step31 | with the patch |
| --- | --- | --- |
| KWin 5.27.11, x86_64 | 4 of 5 | 5 of 5 |
| Weston 13, x86_64 / i686 | 4 of 5 / not run | 5 of 5 / 5 of 5 |
| X11, 24 bits, x86_64 | 5 of 5 | 5 of 5 |
| `mode`: only the mode changes, the window keeps its size | 5 of 5 (KWin, also Wine 11.23 there) | 5 of 5 (Weston x86_64, KWin i686) |

## Three changes at once

The review of step34 asked for it. [layered-change.c](layered-change.c): a layered window with a picture that has a transparent quarter gets another region, another transparency and another size at once, and draws nothing. In each of the six orders, and then all three are taken back. [layered-change.py](layered-change.py) compares nine points.

    x86_64-w64-mingw32-gcc -O2 -Wall -static -o layered-change.exe layered-change.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test ./layered-change.py wine layered-change.exe

**Windows 10 (19045.6466) and 11 (26300.10251), x86_64 and i686, 2027-01-01: all nine points right in all 13 cases** ([results](../windows-l1-minimized-2027-01-02/README.md)). So a new transparency without a picture is shown, in every order.

step35, 2027-01-01:

- **The picture, the region and the size** are right in all 13 cases, in KWin 5.27.11 (x86_64) and Weston 13 (i686). Nothing is cut off.
- **The transparency** can't be seen there: 6 of 13 fail, each time only in that. winewayland gives it to the compositor with wp_alpha_modifier_v1, and KWin 5.27, Weston 13 and our labwc don't have that protocol (their list of globals, with WAYLAND_DEBUG=1).
- In [order-compositor](../winewayland-config-order/README.md), which has the protocol, Wine sends 128 in the six cases and 255 when it is taken back, and commits it. x86_64 and i686 of step35 the same, and **unchanged Wine 11.23 too.**

So no fault was found and nothing is changed. A first version of this section said that winewayland does nothing with the value. That was wrong: what the compositor can't do was taken for what Wine does.

Not seen yet: the picture itself in a compositor that has the protocol. Without the protocol a constant transparency has no effect, with or without a picture.

Under X11 without a compositing manager there is no transparency either, so the test says nothing there.
