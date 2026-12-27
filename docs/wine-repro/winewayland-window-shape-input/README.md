# The mouse over the parts of a window that can't be seen

For [winewayland-window-shape-input](../../../patches/candidates/winewayland-window-shape-input/README.md) and its
[v2](../../../patches/candidates/winewayland-window-shape-input-v2/README.md).

## shape-input.c

A big window and a small one on top of it, sixteen cases. The left half of the small one is always visible, the right half is hidden by a region, by alpha 0 or by a
color key, or not at all. For each half the mouse moves there and clicks, and the program says which window got it.

    x86_64-w64-mingw32-gcc -O2 -Wall -o shape-input.exe shape-input.c -lgdi32

- Without an argument it moves the mouse itself, with SetCursorPos() and SendInput(). For Windows, and for Wine's server without a driver.
- `external` prints `POINT x y` and waits for somebody else. SendInput() doesn't go through Wine's drivers, so for them the mouse has to come from the
  compositor: Weston in Xvfb (`--backend=x11 --shell=desktop`), and xdotool moves the mouse of Xvfb. Read the output line by line without a buffer.

Weston 13 aborts (`confined_pointer_grab_pointer_motion`) if the big window has the size of the screen: Wine confines the pointer to it, and the
pointer then goes to the small one. Not looked at further, KWin was not tried.

## Measured in the container, 2026-12-27

The left half goes to "top" in each case but the last one. x86_64 and i686, and x86_64 with a surface scale of 1.5 that was forced in a test build:

| Case, right half of the window | pr14-core-6 | with the patch | server alone (SendInput) |
| --- | --- | --- | --- |
| plain; region made whole; region taken away | top | top | top |
| outside of the region: set before or after the window is shown, window made higher, moved, hidden and shown | below | below | below |
| alpha 0 in UpdateLayeredWindow() | **top** | below | **top** |
| alpha 1 in UpdateLayeredWindow() | top | top | top |
| color key | **top** | below | **top** |
| the whole window has alpha 128 or 0, SetLayeredWindowAttributes() | top | top | top |
| WS_EX_LAYERED and WS_EX_TRANSPARENT, both halves | below | below | below |

[Windows 10 and 11](../windows-measure-shape-2026-12-27/README.md) give the same as the column "with the patch", but "below" on both sides if the whole window has alpha 0.

### Why a region worked here and not in Inventor

    shape-input.exe external between

One more case: outside of the region again, but with a hidden window between the small and the big one.

| | pr14-core-6 | with the patch |
| --- | --- | --- |
| x86_64 and i686, right half | **NOBODY** gets the move and the click | below |

The compositor sends the mouse to the small window. process_mouse_message() in win32u then sees that the point is outside of its region, and tries the next window in the order, but only if that
one is its owner. With any window between them, also a hidden one, the message is thrown away. In Inventor a dialog with a region of many parts was under the cursor, and v1 of the patch, which only
changes this, fixed it there. **What was next in the order in Inventor was not recorded** (R75), so that it was this very case is a conclusion. The case was not run on Windows; that a region lets the
mouse through is measured there.

## Open

- **Defect in Wine, every driver:** WindowFromPoint(), SetCursorPos() and SendInput() don't know alpha 0 and the color key, and give "top". Windows gives "below".
- **Defect, also with v1 of the patch:** a layered window with alpha 0 as a whole takes the mouse. On Windows it doesn't. Corrected in v2.
- **Defect in Wine, every driver:** process_mouse_message(), see "order" below. It needs its own patch, after the results from Windows.

## hit-paths.c

Asks for three ways apart (R74): "at" is WindowFromPoint(), "move" and "click" are the messages that arrived. Also points at the edge, in the part that was added to a window, and at its new place.
Each call is checked, INVALID and exit code 2 if one fails. "nobody" is a result.

    hit-paths.exe [external] [shapes|order|life]

- shapes, 12: region, alpha of each pixel, a ring, a dithered window with a hole, color key, alpha 0 and 1 for the whole window in both ways of setting it.
- order, 10: a window between the two that is hidden, visible, disabled, on top, of another thread, of another process; capture; HTTRANSPARENT.
- life, 7: hidden and shown, another owner, the owner hidden, without an owner for a moment, which on Wayland gives it three surfaces one after another.

**Container, 2026-12-27**, "external", pr14-core-7 and v2, x86_64 and i686. Points where not everything is as the picture shows:

| Case | pr14-core-7: at / move / click | with v2 |
| --- | --- | --- |
| alpha 0, right half | top / below / below | the same |
| dithered window, in its hole | top / **top / top** | top / below / below |
| SetLayeredWindowAttributes() with alpha 0 | top / **top / top** | top / below / below |
| UpdateLayeredWindow() with a constant alpha of 0 | top / top / top | the same |
| a disabled window between, both halves | between / nobody / nobody | the same |
| HTTRANSPARENT, the window behind belongs to another thread, SendInput() | between / nobody / nobody | the same |

**[Windows 10 and 11](../windows-measure-order-2026-12-27/README.md), 2026-12-27.** Move and click of the build with [the order of the windows](../../../patches/candidates/winewayland-client-surface-order/README.md) are the same in all cases but three:

| Case | Windows: at / move / click | Wine |
| --- | --- | --- |
| HTTRANSPARENT, a window of the same thread between | between / between / between | between / nobody / nobody |
| region, a window of another process between | between / between / between | between / **below / below** |
| UpdateLayeredWindow() with a constant alpha of 0 | below / below / below | **top / top / top** |

- A disabled window between, and HTTRANSPARENT with a window of another thread: nobody, in Windows too. So "nobody" there is right, and process_mouse_message() has to be changed only for the first case.
- WindowFromPoint() doesn't know alpha 0 and the color key with any driver of Wine. Windows does.

- `fail-shape.c`: every second allocation for the parts fails (R70).
- `region-log.py`: from the output with WAYLAND_DEBUG=1, which region each surface has at each commit with an image (R71).

## shape-rects.c

    bash shape-rects.sh WINE_SOURCE

Takes get_shape_rects() out of the driver and runs it with 6000 random shapes and some difficult ones, with the address and undefined behavior sanitizers. It compares each pixel, also at a
scale of 1 to 2. Results are on the page of v2.

## region-cost.c

A Wayland program without Wine: how long a region of N parts takes until the compositor has answered. Weston: 1024 parts 1.8 ms, 2048 4.3, 4096 20.8, 8192 52.6, 16384 end the connection. The limit of the
patch comes from that.

## under-cursor.c

Looks at the windows under the cursor in a running program, 50 times a second: class, size, layered or not, region. No titles or contents. The question it is for: is there
an invisible window under the cursor when the rectangle of Inventor stands still?

    bash docs/wine-repro/winewayland-window-shape-input/under-cursor.sh PACKAGE_DIRECTORY

Inventor has to run, from l4.sh. Ten seconds to get ready, then 15 seconds of looking.

Since 2026-12-27 (R75): for each window with a shape also what is next in the order, hidden or not, whether that is the owner, and whether it belongs to another thread. `under-cursor.sh PACKAGE_DIRECTORY PID` chooses
the process. If more than one runs, it stops instead of taking the first.
