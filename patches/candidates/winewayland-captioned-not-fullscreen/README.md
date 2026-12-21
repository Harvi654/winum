# Candidate: winewayland-captioned-not-fullscreen

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23, also with the other winewayland candidates), not yet tested.

## Problem
Inventor 2027 on the Wayland driver under Hyprland (with the withdrawn
candidate `winewayland-tiled-not-maximized`): Inventor started
fullscreen and the pointer could not leave its monitor.

## Cause
Window dump afterwards: main frame `AfxMDIFrame140u`, style
`0x14cf0000` (caption, sizing frame, **not** maximized), rect
(0,0)-(3078,1734), the whole monitor. `wayland_win_data_get_config()`
derives the Wayland state from the Win32 window: a window that covers
its monitor (`WINE_SWP_FULLSCREEN`) is FULLSCREEN unless it is maximized
with a caption, so Wine asked Hyprland for fullscreen. The same can
happen without that candidate when an application saved a normal
window placement as large as the monitor (on Wayland the work area is
the whole monitor).

## Fix
In `wayland_win_data_get_config()` a window with a full caption and
`WS_THICKFRAME` is not reported as fullscreen when it merely covers the
monitor; it gets no state, and the compositor's next configure (tile,
maximize) sizes it.

## Limits / open
- A windowed game with a caption and sizing frame resized exactly to the
  monitor no longer becomes fullscreen on its own (borderless and
  non-resizable windows still do).
- No Wine test: the state is a request to the compositor.

## How to test (Inventor flake)
Add `"winewayland-captioned-not-fullscreen"` to `wineCandidates`.
Inventor starts tiled (or maximized) in Hyprland, not fullscreen; the
pointer moves freely to the other monitor; Hyprland's fullscreen binding
still works.
