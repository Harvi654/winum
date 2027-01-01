# A program ends when it moves a mouse that isn't there

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step28, not in patches/series.

In plain words: a program may put the mouse pointer somewhere. If the computer has no mouse at that moment, the program was closed at once, without a word.

## The problem

Found by the [paired tests of Wine](../../../docs/compatibility/review-step26.md#l2-the-tests-of-wine), run 53070043084, kwin 6.8.4 with its virtual backend, which has no input devices. user32 input ended with exit code 1, in Wine 11.23 with the released patches and with the consolidated series:

    error marshalling arguments for warp_pointer (signature ooffu): null value passed for arg 1
    Error marshalling request for wp_pointer_warp_v1.warp_pointer: Invalid argument

WAYLAND_ClipCursor() gives wl_pointer to wp_pointer_warp_v1.warp_pointer. It is NULL if the seat has no mouse, and the protocol doesn't allow that. libwayland then gives up the whole connection, and the driver ends the process. wayland_pointer_update_constraint() looks whether there is a wl_pointer, only this place didn't. It is a fault of Wine, not of the series.

**[?]** That a user meets it: a tablet or a laptop whose only mouse was unplugged, and a program that calls SetCursorPos(). Nobody has reported it.

## The fix

Without a mouse nothing is asked of the compositor. GetCursorPos() gives what the program has set, as before: the server keeps it.

## Validation

| Level | |
| --- | --- |
| L0 | applies to the consolidated series and to Wine 11.23 with the released patches, --fuzz=0. The driver builds here without a warning. The full build is step28, run 53080480427, both architectures |
| L1 | nothing to measure: on Windows SetCursorPos() doesn't end a program without a mouse |
| L2 | run 53080480454, the correction on both sides, KWin 6.8.4: user32 input, msg and win come to their end, x86_64 and i686 |
| L3 | the same: without it, in run 53070043084, all three ended early on both sides. Not possible here: KWin 5.27, Weston 13 and sway 1.9 don't have the protocol. With a mouse nothing changes: splitter 8 of 8 (KWin), user32 input as before (Weston) |
| L4 | nothing broken with a mouse: **right in Inventor (DirectX 12, then 11) and AutoCAD with step28,** KDE, kwin 6.8.4, radv, 2027-01-01. Without a mouse no program was tested |

<!-- winum-test: l3-only: a compositor without a mouse, the driver has no counterpart on Windows -->
