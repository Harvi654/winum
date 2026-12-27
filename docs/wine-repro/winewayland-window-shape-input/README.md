# The mouse over the parts of a window that can't be seen

For [winewayland-window-shape-input](../../../patches/candidates/winewayland-window-shape-input/README.md).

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
one is its owner. With any window between them, also a hidden one, the message is thrown away. This is what happened in Inventor. The case was not run on Windows; that a region lets the
mouse through is measured there.

## Open

- **Defect in Wine, every driver:** WindowFromPoint(), SetCursorPos() and SendInput() don't know alpha 0 and the color key, and give "top". Windows gives "below".
- **Defect, also with the patch:** a layered window with alpha 0 as a whole takes the mouse. On Windows it doesn't.

## under-cursor.c

Looks at the windows under the cursor in a running program, 50 times a second: class, size, layered or not, region. No titles or contents. The question it is for: is there
an invisible window under the cursor when the rectangle of Inventor stands still?

    bash docs/wine-repro/winewayland-window-shape-input/under-cursor.sh PACKAGE_DIRECTORY

Inventor has to run, from l4.sh. Ten seconds to get ready, then 15 seconds of looking.
