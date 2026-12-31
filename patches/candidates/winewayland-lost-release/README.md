# A button whose window was closed by the press

Status: **replaced by [version 4](../winewayland-lost-release-v4/README.md)**. Not in patches/series, in step20 and step21. Applies after [winewayland-held-buttons-v2](../winewayland-held-buttons-v2/README.md).

In plain words: a double click in the Open dialog closes the dialog at the second press, while the button is still down. The dialog is gone when the finger goes up, and KDE then tells nobody that the button was released. Inventor believed for 20 seconds that the button is held. That is why the mouse wasn't seen until the next click.

## The problem

**Observed** by the maintainer, Inventor 2027, KDE Plasma 6.8.4, since step16: after a part is opened with a double click, the mouse sometimes can't be seen until a click. In the record of step19 no release comes after the press, a window of Inventor holds the mouse for 20.4 s, and Inventor has set no cursor ([hold-report.py](../../../docs/wine-repro/winewayland-cursor-lost/README.md)).

**Reproduced** with [release-lost](../../../docs/wine-repro/winewayland-release-lost/README.md): a window that is destroyed when it is pressed. What the compositors send:

| | the surface is destroyed | the button is released |
| --- | --- | --- |
| KWin 5.27.11, Weston | leave | **no release**, but enter for the surface below |
| labwc 0.7.1 | leave, and enter for the surface below | release, to the surface below |

So with KWin and Weston the button stays down for the programs until it is pressed again.

## The fix

When the pointer enters a surface, every button that Windows still believes to be held is released there. The surface may be one of another process, so the held buttons are kept as a property of the desktop window, as winex11 keeps its clip window. Only buttons that the driver itself has pressed are released, not those of SendInput().

## Validation

| Level | |
| --- | --- |
| L0 | applies on step19 with --fuzz=0, the driver builds here. The build is step20 |
| L1 | nothing to measure: on Windows the release always comes |
| L2 | the driver has no tests. user32 input: the same failures with and without it (Weston) |
| L3 | release-lost, x86_64 and i686, 9 cases each. KWin and Weston: the button stays down in 7 of 9 before, in 1 now, see below. labwc: in 1 before and now, one more case isn't valid there. Never two releases was written here, but only one process was counted. With a resize over a window of another process there are two. **splitter is wrong in KWin,** modes 6 and 7: a drag that goes from a layered window to the one below ends. That wasn't found then. Both are corrected in version 3. drag-release 4 of 4 (Weston, KWin), edge-drag 8 of 8 and splitter 8 of 8 (both also i686), on-screen 9 of 9, cursor-clip 8 of 8, dialog-owner 13 of 13, owner-circle 5 of 5, drag-out as before, all-stress 25 s without a hang |
| L4 | Inventor 2027, step20, DirectX 12, KDE Plasma 6.8.4, radv Mesa 26.3.2, 2026-12-31, two runs of 388 and 109 s: **the mouse is always seen, everything right** (the maintainer). Exit 0. Of the 46 and 298 times that a window held the mouse, the longest that were looked at ended with the release of the button. The second record has a surface that went away with the button down, and nothing held the mouse after it. PaddedBorderWidth and BorderWidth weren't reset for these two runs, a mistake of l4.sh that is corrected; BorderWidth was 1, the same width as otherwise. **AutoCAD 2027,** step20, 2026-12-31, 322 s: nothing changed and nothing got worse (the maintainer). Its exit code was 96, as with step16 before |

<!-- winum-test: l3-only: Windows always tells the release; the compositor that doesn't has no counterpart there -->

## Open

- **labwc: the button is released too early now**, at the enter and not when the finger goes up. Before it was right there. The driver can't tell the two compositors apart at the enter. A drag that begins in a window that is destroyed at once would end there. No program is known that does it.
- If there is no window of Wine below, nobody tells the program anything. The button stays down until the pointer comes into one.
- Hyprland isn't measured.
- Something else, seen in the same records: the pointer has no image for about a second when it comes into a new window whose program is busy, at the start of Inventor and when the Vault window closes (1.1 and 1.2 s). It comes back by itself. Not reported by the maintainer, nothing is changed for it.
