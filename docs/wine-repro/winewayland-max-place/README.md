# Is a maximized window where the program believes it is?

max-place.exe shows a maximized window with a red client area. [max-place.py](max-place.py) finds the red area on the screen, moves the real mouse to four points, and prints what the program was told, next to what Wine asked the compositor for and what that answered.

    x86_64-w64-mingw32-gcc -O2 -Wall -o max-place.exe max-place.c -lgdi32
    DISPLAY=:50 WAYLAND_DISPLAY=wl-test python3 max-place.py LOG wine max-place.exe

## Measured, 2027-01-01

x86_64, drawn with GDI, scale 1, nested in X. Ours is step27's code. "Beside" is how far the client area and the mouse are from where the program believes them, in points to the right and down.

| | Wine 11.23 | ours | The answer to set_maximized |
| --- | --- | --- | --- |
| KWin 5.27.11 | 4,4, and 4 points are missing at the right and the bottom | **0,0** | maximized, the size of the screen |
| Weston 13 | the same | **0,0** | the same |
| labwc 0.7.1 | the same | **0,0** | the same |
| **sway 1.9,** tiled and floating | 4,4 | **8,8** | **not maximized.** First 0x0 without a state, then the size of the screen with one state that isn't maximized |

**Where the compositor maximizes, the series corrects a fault of Wine 11.23. Where it refuses, the series makes it worse,** since our frame has the width that Windows has.

## What happens in sway

Seen in the protocol, step27's code:

1. Wine asks for set_maximized before the first commit.
2. sway answers configure(0, 0) without a state. Wine takes WS_MAXIMIZE away from the window, **and keeps its place and size:** -8,-8 to 1288,808 on a screen of 1280x800. The program is told that it isn't maximized.
3. So the window is a normal one that is larger than the screen. Its geometry is all of it, 1296x816, with the frame, and no size but this one is allowed: set_min_size and set_max_size are 1296x816.
4. sway answers configure(1280, 800) with one state. Wine doesn't follow a size that comes without maximized, fullscreen, resizing or tiled.
5. sway shows the corner of the frame at the corner of the screen. The program believes that the frame is outside of it.

Read in the source: 2 is NtUserSetWindowLong() in wayland_configure_window(), 4 is the comment "Ignore size hints" there, 3 is the end of wayland_surface_reconfigure_geometry(). Wine 11.23 has 2 to 5 too, with 4 points.

**[?]** That sway lets the window float because its smallest and largest size are the same. A tiled window would have been told so, and it wasn't.

## Two ways to correct it

Nothing is changed yet. Neither needs the name of a compositor or a fixed shift.

| | What | For | Against |
| --- | --- | --- | --- |
| A | The window stays maximized for the program, and its frame is cut off as in KWin, if the compositor refuses but gives it the whole screen | The program sees what it sees on Windows. The place is right, as in KWin | A tiling compositor may give it half of the screen later. Then it has to become a normal one |
| B | The window becomes a normal one in all: it gets its restored size when WS_MAXIMIZE is taken away | The state is the one of the compositor. sway could tile it then | The program asked for a maximized window and gets another one. Where a tiled window is, a compositor doesn't tell |

To be measured first: what Hyprland answers. A comment in the driver, of pull request 14, says that it maximizes a tiled window again when it is asked to unset the state.
