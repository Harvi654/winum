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

## cursor-two.exe, whose picture stays? 2026-12-31

Two windows with cursors that have different hot spots. The one of the left window is destroyed, and the pointer goes there from the right window. KWin and Weston, step16 with our corrections and Wine 11.23 alone (KWin): the picture of the **right** cursor stays, and GetCursorInfo() names the right cursor too, because SetCursor() fails for a destroyed one. The picture and what the system says agree. On Windows the state is measured, the picture isn't.

## A window of another process, 2026-12-31

cursor-foreign.c has a window of a second process in its own, as Inventor has the Home page. `cursor-lost.py LOG wine cursor-foreign.exe` looks at the pointer 25 times: the arrow, the hand, a cursor of its own and none, then the window is hidden, destroyed, or its process ends, with and without a dialog above.

- The arrow of the other process is drawn by Wine and not by the compositor. That is the white arrow in Inventor. See [win32u-foreign-cursor-names](../../../patches/candidates/win32u-foreign-cursor-names/README.md).
- **The invisible mouse didn't come here,** neither with step17 nor with step18. If the other process had no cursor and ends, there is none until the mouse is moved.
- A new surface has no cursor. When the pointer comes into it, the compositor is told to show nothing until the program has read its messages, here for less than half a second. Whether a program that loads something makes that long is **open**.

In Inventor with step18 the maintainer saw the problem once. `L4_TRACE=cursor` for l4.sh records it, cursor-report.py says when the pointer wasn't seen and what came before.

The scripts read the log of libwayland 1.22 (`[1234567.890] wl_pointer@19`) and of 1.26 (`[15:25:01.123456] wl_pointer#19`), both tried here. With one that they don't know cursor-report.py says INVALID and what the log has.

## Inventor, 2026-12-31, step19

The first record that could be read: the compositor was told to show nothing 27 times and the pointer was away 18 times, the longest for 5.6 s and 3129 moves. **In that time no program set a cursor, and the driver had been asked for none before.** So the driver does here what the programs say. What isn't known:

- It is **Inventor** itself, not the browser with Home: it sets the waiting cursor and none by turns, and none is the last one.
- Second record (step19, DirectX 12, KDE Plasma 6.8.4, radv, the maintainer): **a window of Inventor holds the mouse all the time that the pointer isn't seen**, for 19 s and longer, over several windows. A window that holds the mouse gets the moves and nobody gets WM_SETCURSOR, so no cursor is set. A click ended it.
- **Why the window doesn't let the mouse go: the release of the button never came.** The part was opened with a double click in a dialog. The dialog is closed by the second press, and KWin tells nobody of the release then ([release-lost](../winewayland-release-lost/README.md)). [hold-report.py](hold-report.py) shows it: the button is still down when the window takes the mouse, and 20.2 s later the next thing is a new press. Corrected with [winewayland-lost-release](../../../patches/candidates/winewayland-lost-release/README.md), in step20. **The mouse is always seen in Inventor with it,** two runs, DirectX 12.
- The case where Windows frees the mouse and Wine doesn't ([case 9](../windows-measure-capture-2026-12-31/README.md)) isn't the cause here. It stays a difference.
