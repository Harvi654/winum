# Candidate: winewayland-keep-compositor-fullscreen

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23, also with the other winewayland candidates), not yet tested.

## Problem
Inventor 2027 on the Wayland driver under Hyprland: after making the main
window fullscreen with Hyprland's key binding, any click inside Inventor
leaves fullscreen again. Maximized works.

## Cause
`wayland_win_data_get_config()` derives the window state from the Win32
window: Inventor is maximized with a caption, so its state is MAXIMIZED
(0x1), not FULLSCREEN, also while the compositor has it fullscreen.
`wayland_surface_update_state_toplevel()`, run on window changes outside
a configure, sends `xdg_toplevel_unset_fullscreen()` whenever the
compositor's current state has fullscreen and the window state does not.
A click that activates a window triggers that. Hyprland follows the
request and leaves fullscreen.

Measured in an agent-workspace KWin session (2026-12-16, trace+waylanddrv):
`xdg_toplevel_handle_configure hwnd=... 1280x720,0x9` then
`wayland_surface_update_state_toplevel ... window_state=0x1 processing->state=0x9`;
KWin itself ignores the unset request, so the symptom shows on Hyprland only.

## Fix
`struct wayland_surface` remembers whether Wine asked for fullscreen
(`fullscreen_requested`, updated at every state update from the window
state). `xdg_toplevel_unset_fullscreen()` is only sent when Wine had asked
for it; a fullscreen state the user set in the compositor stays until the
compositor ends it.

## Limits / open
- An application cannot leave a compositor-set fullscreen by itself any
  more (it never knew it was fullscreen; on Windows there is no such state).
- The maximized state has the same pattern (`unset_maximized` when the
  window is not maximized); not changed.
- No Wine test: the difference is in requests to the compositor.

## How to test (Inventor flake)
Add `"winewayland-keep-compositor-fullscreen"` to `wineCandidates`, make
Inventor fullscreen with the compositor's binding, click in the 3D view and
the ribbon: it stays fullscreen; the binding toggles it back.
