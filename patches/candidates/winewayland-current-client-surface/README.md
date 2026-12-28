# Candidate: winewayland-current-client-surface

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23 **and after `winewayland-hide-obscured-client`**, whose
`wayland_client_surface_update()` it changes). Second version, after
the first one turned out to do nothing for the case it was written for
(below).

## Problem
Inventor 2027 on the Wayland driver (Hyprland), Home page (WebView2
rendered by its GPU process, see `winewayland-gl-other-process`): the
page is drawn for a moment after start, then goes black; it comes back
when the pointer moves over it, and it is black while Inventor is
fullscreen.

## Cause
Trace (`WINEDEBUG=trace+waylanddrv`, 2026-12-17, user's Hyprland): the
Home window `0x40168` has two client surfaces in Inventor's process
(`wayland_client_surface_update 0x40168/0x...4500` and `.../0x...4640`,
alternating). win32u's `update_client_surfaces()` calls `update` on every
client surface of the window, and `wayland_client_surface_update()`
attached each of them as a `wl_subsurface` of the toplevel, placed right
above it - so the last one updated ends up lowest, and the other one
above it. `set_client_surface()` keeps one current client surface per
window (`data->client_surface`, the one that presented last) and detaches
the previous one, but `update` ignored that. When the stale surface (an
old, black frame) ended up on top, the page looked black until the live
surface presented again; a resize (fullscreen) updates all of them.

## Fix
v1: `wayland_client_surface_update()` only attached a client surface if
it was the window's current one in the driver data
(`data->client_surface`). But the Home window belongs to the WebView2
browser process, and Inventor's process, which shows its client
surfaces, has no driver data for a window of another process:
`wayland_win_data_get()` returned NULL, the check never ran, and a
stale surface could still cover the live one. Found 2026-12-20 with the
harness running Inventor itself: after a float/unfloat the Home page
stayed black, and `WAYLAND_DEBUG=client` showed two subsurfaces of the
main window, one getting the WebView's frames (`wl_surface#90`) and one
created during the float that was never detached (`wl_surface#99`), on
top.

v2: the driver keeps a list of its client surfaces (also of windows of
other processes), and each records the serial of its last present. A
surface is attached only while no other surface of the same window
presented after it, and a present detaches the window's other surfaces
(and attaches this one if it was detached).

## Test log
- 2026-12-20, v2, harness `frametest` (`custom remote`, `custom remote
  lazy` twice each, `remote lazy`, `custom remote lazy busy`, `custom`,
  `dpi`, `custom nogl`): no frame stripes, GL child drawn in every step.
  Inventor in the harness: see the result log in
  `win32u-swapchain-presenter-thread`.

## Limits / open
- Windows that really show two client surfaces at once (two swapchains on
  one HWND, both presenting) show only the last presenter, as
  `set_client_surface()` already did.
- No Wine test.

## How to test (Inventor flake)
Add `"winewayland-current-client-surface"` after
`"winewayland-hide-obscured-client"` in `wineCandidates`. The Home page
stays drawn after start without moving the pointer, and in fullscreen.
