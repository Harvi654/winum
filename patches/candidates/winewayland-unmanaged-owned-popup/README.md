# Candidate: winewayland-unmanaged-owned-popup

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23, also with the other winewayland candidates), not yet tested.
Supersedes `winewayland-unmanaged-layered-tool` (a narrower rule, only
layered tool windows); use one or the other, not both.

## Problem
Inventor 2027 on the Wayland driver (Hyprland): small windows that belong
next to the cursor or to a panel appear somewhere else, mostly centered:
the sketch dimension input box, the WPF shadow lines (a black line that
could be dragged away), and Hyprland warped the pointer to them.

## Cause
Window dump while they were shown (EnumWindows, styles, owner):

| window | style | exstyle | owner |
|---|---|---|---|
| `#32770` "HUDFieldDialog" (dimension input) | `0x95000044` popup, no caption | `0x00010000` | main frame |
| WPF shadow `HwndWrapper[...]` | `0x96080000` popup + sysmenu | `0x00080080` layered tool | main frame |

`is_window_managed()` makes a window managed (an `xdg_toplevel`) when it
is shown activated, and a popup with `WS_SYSMENU` counts as having a
caption. A Wayland client cannot position a toplevel, so the compositor
picks the place.

## Fix
First rule after "child windows are not managed": an owned `WS_POPUP`
without `WS_CAPTION`, `WS_THICKFRAME` and `WS_EX_APPWINDOW` is not
managed, whether activated or not. Unmanaged windows become subsurfaces
of their owner at their Win32 position. Keyboard input still reaches them:
key events go to the toplevel's Wayland surface and win32u delivers them
to the Win32 focus window.

## Limits / open
- Windows with a caption (Inventor's "Properties" panel, file dialogs)
  stay toplevels and are still placed by the compositor.
- An owned captionless popup the user expects to move with the compositor
  (rare; such windows usually move themselves) now follows its owner.
- No Wine test: management is a driver decision with no Win32-visible
  result.

## How to test (Inventor flake)
Replace `"winewayland-unmanaged-layered-tool"` with
`"winewayland-unmanaged-owned-popup"` in `wineCandidates`. In a sketch,
the dimension input box must appear next to the dimension and take typed
values; no separate window for it in `hyprctl clients`; the shadow lines
sit at the panel edges.
