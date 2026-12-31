# The pointer when its cursor is destroyed

Status: **trial**, waits for review and for L4. Not in patches/series, not in step16, in step18. Applies after [winewayland-cursor-request-order-v2](../winewayland-cursor-request-order-v2/README.md).

In plain words: a program may throw away a mouse cursor that is just being used. On Windows it stays until the program sets another one. In Wine on Wayland the mouse could become invisible then.

## The problem

The maintainer, Inventor 2027 on step16: after the first document has loaded, the mouse sometimes can't be seen until a click. The logs have "Failed to get icon info" for two cursors.

**Measured,** Wine 11.23 too: when the pointer comes into a window whose cursor was destroyed, the driver reads the image of the cursor, gets none, and tells the compositor to show nothing ([cursor-lost](../../../docs/wine-repro/winewayland-cursor-lost/README.md)). That this is what happens in Inventor is a **hypothesis** until it was run there.

## The fix

If the image can't be read, the pointer keeps the image or the shape that it has.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step17 with --fuzz=0, the driver builds here. The build is step18 |
| L1 | Windows 10 and 11, 64 and 32 bit: a cursor in use that is destroyed stays the cursor of the thread and of the pointer, and CURSORINFO says that it is shown. GetIconInfo() fails for it. win32u does the same, so only the driver is changed. **What the eye sees on Windows then wasn't recorded** |
| L2 | none, the driver has no tests |
| L3 | cursor-lost: no pointer at 3 of 26 looks before, one at all 26 now. KWin 5.27.11 (images, x86_64 and i686) and labwc 0.7.1 (shapes, x86_64). cursor-order: an old cursor in 0 of 127 checks. cursor-clip 24 of 24, edge-drag 8 of 8, splitter 8 of 8, all-stress 20 s without a hang |
| L4 | Inventor, step18, 2026-12-31: **the problem was seen once more.** So this isn't the only cause, or not the cause |

<!-- winum-test: l3-only: what a compositor shows has no counterpart on Windows; the state of the cursor is measured with cursor-destroyed -->

## What is known, after R140

- **Windows, measured:** GetCursorInfo() still has the destroyed cursor, and says that it is shown.
- **Wine, measured:** the picture stays, and it is the one of the cursor that GetCursorInfo() names, also when the pointer comes from a window with another cursor ([cursor-two](../../../docs/wine-repro/winewayland-cursor-lost/README.md#cursor-twoexe-whose-picture-stays-2026-12-31)).
- **Windows, not measured:** which picture the eye sees.
- The picture also stays if it can't be read for another reason, for example without memory. Then it may be the wrong one, instead of none.

## Open

- If the pointer had no image before, there is nothing to keep, and it stays invisible.
- The image that is kept may be the one of another window, if the pointer comes from there. On Windows SetCursor() fails for a destroyed cursor then and the other one stays too.
