# Candidate: winewayland-hide-obscured-client

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23), tested in Inventor on sway (see below).

## Problem
On the Wayland driver, a child window drawn with OpenGL or Vulkan is shown
even when other windows of the same toplevel cover it. In Inventor 2027,
with `winewayland-gl-other-process`, the Home page (WebView2) is drawn over
an open part: the part's 3D view comes back for a moment when the mouse
moves, then the Home page covers it again.

## Cause
Every such window gets a client surface, a `wl_subsurface` of the
toplevel's `wl_surface`. `wayland_client_surface_update()` and
`set_client_surface()` attached it whenever `NtUserIsWindowVisible()` was
true. Wine clips child windows against each other only in GDI (the visible
region); a subsurface is not clipped, so a covered window is drawn on top.
In addition, `wayland_surface_reconfigure_client()` puts the subsurface
right above the parent surface on every present (win32u updates the client
surface before each present). The window that presented last is placed
lowest, so the two windows take turns, depending on which one drew last.

Window tree with a part open (dump with `EnumChildWindows`, `GetDCEx` +
`GetRandomRgn(SYSRGN)`): the MDI child "Inventor Home" and the part's MDI
child "test.ipt" have the same rectangle and `WS_CLIPSIBLINGS`; the part is
above, so "Inventor Home" and all its children, down to WebView2's
"Chrome Legacy Window", have an empty visible region.

## Fix
`wayland_client_surface_is_shown()`: a window is shown when it is visible
and, unless it is the toplevel itself, its visible region (from a cache DC,
`DCX_USESTYLE`) is not empty. Both attach points use it. win32u updates
client surfaces on every window position change in the toplevel
(`apply_window_pos()` -> `update_client_surfaces()`) and before every
present, so the subsurface is detached when the window gets covered and
attached again when it is uncovered (Home tab selected again).

## Limits / open
- Only fully covered windows. A partly covered window is still drawn whole
  over its siblings, and the stacking of overlapping client subsurfaces
  still depends on present order. That would need restacking the client
  subsurfaces in Win32 z-order (and clipping with the viewport source
  rectangle). Not needed for Inventor so far.
- One extra server call per present for child windows (the cache DC's
  visible region). Toplevel windows (games, most full-window renderers)
  skip it.
- No Wine test: the difference is only in what the compositor shows.
- Review (2026-12-16, not measured): a covered child that keeps
  presenting loses its `wl_subsurface`, so its surface is unmapped and
  gets no frame callbacks; EGL with swap interval 1 or Vulkan FIFO may
  then block in present until the window is uncovered. To test: two
  documents, the background one rendering (or a vkcube child) under
  Hyprland. A safer way to hide would keep the subsurface mapped (e.g.
  below the parent). Ship only together with
  `winewayland-scale-event-deadlock`: the extra `NtUserGetDCEx` in
  `update_client_surfaces` takes the user lock there too.

## How to test (Inventor flake)
Together with `winewayland-gl-other-process`:
`wineCandidates = [ "winewayland-gl-other-process" "winewayland-hide-obscured-client" ];`,
open a part, move the mouse over the 3D view: the Home page must not
appear over it. Select the Home tab: the Home page must come back.
