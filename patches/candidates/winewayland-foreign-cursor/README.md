# Candidate: winewayland-foreign-cursor

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23, also with the other winewayland candidates), not yet tested.

## Problem
On the Wayland driver the mouse pointer disappears over Inventor's Home
page (WebView2) once that page is drawn (`winewayland-gl-other-process`).

## Cause
WebView2's browser process owns the child window under the pointer and
sets its cursor there. The server sends the cursor change
(`WM_WINE_SETCURSOR`) to the process that owns the toplevel, Inventor,
whose Wayland connection has the pointer. The cursor handle belongs to
the browser process: `NtUserGetIconInfo()` fails for it ("icon handle from
other process"), and `wayland_pointer_update_cursor_buffer()` then clears
the cursor. winex11 ends up with the default X cursor in the same case.

## Fix
`wayland_pointer_set_cursor_shape()`: when the cursor's icon info can't be
read, use `WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_DEFAULT`. Needs the compositor's
cursor-shape protocol (Hyprland, sway, KWin, GNOME 48+); without it the
pointer stays hidden as before.

## Limits / open
- Always the arrow: an I-beam over text or a hand over links in the
  WebView shows as the arrow. Showing the real shape would need the
  cursor's resource name across processes (win32u/server work).
- An invalid cursor handle of the own process now also shows the arrow
  instead of nothing.

## How to test (Inventor flake)
Add `"winewayland-foreign-cursor"` to `wineCandidates`, start Inventor
and move the pointer over the Home page: the arrow must stay visible.
