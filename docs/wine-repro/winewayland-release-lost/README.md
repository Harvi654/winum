# Is a button released when its window was closed by the press?

[release-lost.c](release-lost.c) opens a window over another one, and the window goes away while a button is pressed in it: destroyed or hidden, by the first or the second press, with the window below in the same process, in another one, or none. It prints if the button is held, who got the release, and if later moves have the button. [release-lost.py](release-lost.py) moves and presses the mouse and prints what the compositor sent.

    x86_64-w64-mingw32-gcc -O2 -Wall -o release-lost.exe release-lost.c -lgdi32
    DISPLAY=:N WAYLAND_DISPLAY=... release-lost.py LOG wine release-lost.exe      in a compositor that runs in the X server :N

## Results, 2026-12-31, x86_64

The button is still held after it was released and the mouse was moved, step19 and with [winewayland-lost-release](../../../patches/candidates/winewayland-lost-release/README.md):

| | KWin | Weston | labwc |
| --- | --- | --- | --- |
| 0 the window stays | no, no | no, no | no, no |
| 1 destroyed when pressed | **yes**, no | **yes**, no | no, no |
| 2 hidden when pressed | no, no | no, no | no, no |
| 3 destroyed by the second press | **yes**, no | **yes**, no | no, no |
| 4 destroyed, the one below takes the mouse | **yes**, no | **yes**, no | no, no |
| 5 destroyed, another process below | **yes**, no | **yes**, no | no, no |
| 6 destroyed, nothing below | **yes**, **yes** | **yes**, **yes** | **yes**, **yes** |
| 7 destroyed by the right button | **yes**, no | **yes**, no | not valid, the press before it closed the window |
| 8 destroyed 200 ms after the press | **yes**, no | **yes**, no | no, no |

i686 has the same results with the patch. The window below gets one release, never two. In case 6 the button is free as soon as the pointer comes into a window of Wine.
