# A window that its program minimizes comes back at once

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step34, not in patches/series. Needs [winewayland-quick-state-changes](../winewayland-quick-state-changes/README.md).

In plain words: a program minimizes its window. It went away from the screen, but the program was told that it had been restored.

## The problem

Steps 5 and 25 of [window-states](../../../docs/wine-repro/winewayland-window-states/README.md), Wine 11.23 and step33, in KWin 5.27.11, labwc 0.7.1 and **the maintainer's Plasma with KWin 6.8.4**. Sometimes also a maximized window: the open point "a maximized window that its program minimizes comes back" is this one.

A Wayland program isn't told whether its window is minimized. The driver took each config of such a window for the wish to have it back. What arrives after the request, KWin 5.27:

    -> xdg_toplevel.set_minimized()
    wl_keyboard.leave(...)
    xdg_toplevel.configure(600, 450, array[0])        no state at all, so not "activated"

The window lost the focus, and that is a change of the state too. A window that the user picks in the task bar gets a config **with** "activated".

Looked at with a picture of the screen: the window was gone in both builds. Only the program didn't know, so it may have gone on drawing.

## The fix

The window is restored only for a config with "activated" that was sent after the request.

## Validation

| Level | |
| --- | --- |
| L0 | as the patch before it |
| L1 | [Windows 10 and 11](../../../docs/wine-repro/windows-measure-windows-2027-01-02/README.md#results-of-the-second-version): it stays minimized, WM_SIZE comes once |
| L2 | [with the patch before it](../winewayland-quick-state-changes/README.md#validation) |
| L3 | steps 5, 8 and 25 right in KWin, labwc and Weston. **Back again:** `window-states.exe taskbar`, a normal, a maximized and a fullscreen window, with Alt+Tab in labwc and a script in KWin that does what a task bar does: each has its old state and size. **The same with the real task bar of Plasma,** KWin 6.8.4, 9 of 9 steps |
| L4 | [2027-01-01, Inventor 2027 with DirectX 12 and 11, AutoCAD 2027](../../../docs/compatibility/review-step31.md#l4-of-step34): windows minimized and brought back with the task bar, all right |

## Open

- **It uncovers a fault of win32u:** [SW_SHOWNORMAL of a window that was maximized before](../../../docs/wine-repro/win32u-minimized-commands/README.md) makes it maximized, in Windows normal. Wine 11.23 with winex11 has it too. Before this patch the window was restored by then, so nobody saw it. Windows is measured further before it is corrected.
- **A window that is shown again without becoming the active one** stays minimized for the program until somebody clicks on it. Made with a script in KWin. Where it happens in use isn't known **[?]**. A maximized window had the same before.
- If the program restores the window itself, it doesn't come back on the screen, in Wine 11.23 too, measured in KWin and labwc. Wayland has no request for it.
- sway doesn't minimize. The config there has "activated", so the window is restored as before. With tiles no config comes, as before.
- **Hyprland isn't tested.**

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
