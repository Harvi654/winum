# A long row of windows that own each other (R127)

[owner-depth.c](owner-depth.c) makes a row of any length and puts a last window at its end. [owner-depth.py](owner-depth.py) reads from the protocol whether that window got its place.

    x86_64-w64-mingw32-gcc -O2 -Wall -o owner-depth.exe owner-depth.c -lgdi32
    WAYLAND_DEBUG=1 wine owner-depth.exe parent 0 1 63 64 65 2> LOG; ./owner-depth.py LOG
    WAYLAND_DEBUG=1 wine owner-depth.exe below 0 1 31 32 33 2> LOG; ./owner-depth.py LOG

The results are in [winewayland-no-walk-limits](../../../patches/candidates/winewayland-no-walk-limits/README.md).

- **In Weston run `below` with one count at a time.** Weston 13 needs very long for about 30 subsurfaces in each other. It stops to read, and the client ends the connection ("Error sending request"). Everything after that is invalid, and the script says so. The same was seen with [owner-circle](../winewayland-dialog-owner/README.md).
- Vanilla Wine 11.23 fails all cases, also with no window between. It has no such walk: it tells the compositor no parent, and doesn't look for the window below one with a hidden owner.
