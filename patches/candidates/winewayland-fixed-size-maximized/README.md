# A window of a fixed size can't be maximized

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step34, not in patches/series. Needs [winewayland-quick-state-changes](../winewayland-quick-state-changes/README.md).

In plain words: a window without a border for sizing was made as large as the screen, but it wasn't a maximized one, and couldn't be restored.

## The problem

Step 20 of [window-states](../../../docs/wine-repro/winewayland-window-states/README.md), Wine 11.23 and step33, in KWin 5.27.11 and **the maintainer's Plasma with KWin 6.8.4**. Weston and labwc don't look at the limits. Windows 10 and 11 maximize such a window.

A window of a fixed size has the same smallest and largest size for the compositor. The driver takes these limits back before it asks for the maximized state. But they count only from the next commit on, and KWin decides before that.

## The fix

One commit between the two, and only if the window has such limits. [winewayland-maximized-size-limits](../winewayland-maximized-size-limits/README.md) is the same for the way back.

## Validation

| Level | |
| --- | --- |
| L0 | as the two patches before it |
| L1 | [Windows 10 and 11](../../../docs/wine-repro/windows-measure-windows-2027-01-02/README.md#results-of-the-second-version): maximized, and restored to its size. -3,-3 1286 wide for a screen of 1280, as here |
| L2 | [with the two patches before it](../winewayland-quick-state-changes/README.md#validation) |
| L3 | steps 20 and 21 right in KWin, and as before in labwc and Weston. sway refuses it, as each window |
| L4 | [2027-01-01, Inventor 2027 with DirectX 12 and 11, AutoCAD 2027](../../../docs/compatibility/review-step31.md#l4-of-step34): windows minimized and brought back with the task bar, all right. Whether one of them maximizes a window of a fixed size isn't known **[?]** |

## Open

The commit also applies what else is waiting for that surface, a moment earlier than before. Nothing was seen of that.

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
