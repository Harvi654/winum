# The pointer isn't seen after its cursor was destroyed

The maintainer on step16, Inventor 2027, 2026-12-31: after the first part of a session has loaded, the pointer sometimes can't be seen. One click brings it back. One of the three runs shows `2 :err:cursor:cursor_image_init` in its summary.

    x86_64-w64-mingw32-gcc -O2 -Wall -o cursor-lost.exe cursor-lost.c -lgdi32
    DISPLAY=:N WAYLAND_DISPLAY=wl-test python3 cursor-lost.py log.txt wine cursor-lost.exe

**Measured,** KWin 5.27.11, x86_64, 2026-12-31. Wine 11.23 without patches, step10 and step16 are the same:

| Case | Pointer |
| --- | --- |
| at first, hidden and shown, another window above and closed again | seen |
| a cursor of the program, exchanged for a new one and the old one destroyed | seen |
| **the cursor in use is destroyed, then the window is hidden and shown** | **not seen, also after the mouse moves** |
| another cursor is set | seen again |

**Source:** when the pointer enters a surface, winewayland asks for the picture of the last cursor again. If that cursor is gone, it has none, writes "Failed to get icon info" and tells the compositor to show nothing. When the program sets the same handle again, the server sees no change and tells the driver nothing.

- **That this is what happens in Inventor is a hypothesis.** The logs of the three runs have the message for two cursors, four times each, and here a destroyed cursor gives it again each time the pointer comes in. That it comes at the same time as the lost pointer isn't known **[?]**.
- It isn't from our patches.

With the patch the pointer is seen in all cases, in KWin and in labwc 0.7.1. labwc knows the protocol for the shapes of cursors, KWin 5.27 doesn't.

## cursor-destroyed.exe

Asks what is left of a cursor after DestroyCursor(), in use and not in use. step16 and Wine's own code, 2026-12-31: for a cursor in use DestroyCursor() returns FALSE, **and the cursor is gone all the same.** The thread and the pointer still have its handle, and its picture can't be read anymore. If another thread destroys it, the call returns TRUE. 

**Windows 10 and 11 the same, 2026-12-31:** it stays the cursor of the pointer and is "shown" ([results](../windows-measure-small-2026-12-31/README.md#results)). So the picture must not vanish: [winewayland-destroyed-cursor](../../../patches/candidates/winewayland-destroyed-cursor/README.md), in step18.
