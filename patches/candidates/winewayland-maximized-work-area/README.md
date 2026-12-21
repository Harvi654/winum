# Candidate: winewayland-maximized-work-area

Status: L0 (third version built in the Inventor flake on wine-11.23 with
the other Wayland candidates, 2026-12-18); third version confirmed in
Inventor 2027 on Hyprland (user check, 2026-12-18). Fifth version
(below) built in the flake; Inventor in the harness passed (test log).

## Problem
Inventor 2027 on the Wayland driver (Hyprland, tiled): the main window
has light stripes along its edges and its contents are cut off on the
right and bottom (ribbon, browser, status bar).

## Cause
A window dump (2026-12-17) showed the main frame maximized at the tile
size, rect (-3,-3)-(1525,841) for a 1528x844 configure, but its children
laid out for the whole monitor: MDIClient (0,146)-(3072,1702). Inventor's
custom frame takes the client area of a maximized window from the
monitor work area, and winewayland reports the work area as the whole
output (`display.c`: "We don't have a direct way to get the work area in
Wayland"). The light stripes are the 3 pixel thick frame borders:
`wayland_configure_window()` sized the window exactly to the configured
size, so the borders, which Windows keeps off screen for a maximized
window, were inside the visible surface.

## Fix
- `wayland_configure_window()`: when the compositor maximizes a window
  (not fullscreen), the configured size is sent to the desktop process
  (`WM_WAYLAND_SET_WORK_AREA`, by monitor origin). The desktop process
  keeps it as the work area of that monitor and re-reads the display
  devices when it changed.
- The window is then sized as on Windows: work area plus the frame
  (`AdjustWindowRectEx` without the caption, at the monitor's raw DPI),
  placed so that the frame is outside the work area.
  `wayland_surface_reconfigure_geometry()` shows a maximized window
  that is larger than the configured size from the top-left of its part
  in the work area (was: monitor). It crops the buffer to that part with
  the `wp_viewport` source and sets the window geometry to 0,0 and the
  configured size: Hyprland draws the whole buffer and ignores the
  geometry offset, so the frame was visible with geometry alone. The
  client surfaces (OpenGL/Vulkan), owned subsurfaces, pointer positions
  (motion, confine, warp) and the text input cursor are offset by the
  crop origin (`wayland_surface_content_origin()`).
- `wayland_surface_get_rect_in_monitor()` gets the monitor rects in raw
  coordinates (they were scaled at 1.25 while the window rect is raw).
- The size is sent (and waited for, up to 1 s) only when it differs from
  the monitor's current work area, so the window is laid out with the new
  work area from the first maximize. Sending it on every configure, as
  the first versions did, is not needed; posting it instead (tried) left
  the first maximize of a session laid out for the whole monitor.
- A compositor may keep reporting the maximized state the window asked
  for after it floated the window (Hyprland: 900x700 floating window,
  state maximized|tiled). A "maximized" size not larger than half the
  monitor in both directions is treated as not maximized: the window is
  restored, and the size is not used as the work area.

## Test log
- 2026-12-18, first version (geometry code unchanged): Inventor no longer
  cut off, but the light stripes stayed and the Home page (WebView2)
  stopped rendering.
- 2026-12-18, second version (raw monitor rects, geometry from the work
  area): stripes still visible, also at the top (user check). A trace
  showed the geometry right, (3,3)-(3061,1717); Hyprland draws the
  buffer from 0,0 anyway.
- 2026-12-18, third version (viewport crop, posted message, floating
  check): synthetic test `frametest.c` (in
  `win32u-remote-swapchain-finish`) in a nested Hyprland, scale 1.25:
  tiled, maximized, tiled, maximized, tiled, floating, tiled; screenshot
  after each step, counting rows and columns at each window edge that
  are not the client color. Before: 4 rows/columns of frame at every
  edge in every tiled and maximized step. After: 0 at every edge, with
  `custom` (client = work area, like Inventor) and without (the caption
  stays, as on Windows); the floating window gets its normal frame and
  caption; the remote OpenGL child is drawn in every step (with
  `win32u-remote-swapchain-finish`).
- 2026-12-18, Inventor 2027 with the third version and
  `win32u-remote-swapchain-finish` (result-wl-18): no stripes, nothing
  cut off, Home page stays drawn across maximize toggles (user check).
- 2026-12-18, fourth version (sent again, only on a change): the
  harness (`tools/wayland-harness`) with a new prefix showed the third
  version's first maximize laid out for the whole monitor
  (`client=3840x2160`, work area not there yet); now 3823x2143 from the
  first step.
- 2026-12-20, Inventor 2027 itself in the harness (test copy of the
  prefix state, `tools/wayland-harness`), with a second window on the
  workspace so that tiled is half the screen: after the first maximize
  toggle Inventor stayed maximized (also with result-wl-18, so not new).
  `+waylanddrv`: Hyprland tiled it back (1522x1714, state
  maximized|tiled), the size check treated it as not maximized, but the
  recorded compositor state kept "maximized"; Inventor's next
  SetWindowPos made the driver send `xdg_toplevel_unset_maximized`, and
  Hyprland answered with a maximized configure. `frametest` doesn't move
  itself after a configure, so the harness hadn't caught it.
- 2026-12-20, fifth version (the maximized state is also cleared from
  the recorded configure): harness `frametest` matrix unchanged (no
  stripes, GL child drawn); Inventor: see the presenter candidate's log.
- 2026-12-21, fifth version in the Inventor flake (result-wl-24),
  harness `inventor/e2e.sh` with a second window (`COMPANION=1`):
  maximize/tile/float steps all back to 1522x1714 when tiled, `fs=0`
  (no longer stuck maximized), Home page drawn in every step, hover
  works before and after. Floating now really floats, which showed a
  too-large floating size: fixed by `winewayland-initial-toplevel-scale`.
- Neutron (clean-room description only) documents the same two geometry
  bugs at fractional scales and also crops with the viewport source.

## Limits / open
- One work area per monitor: two maximized windows of different sizes on
  one monitor report their own sizes in turn, and the work area is that
  of the last configured one. Two tiles side by side are each at most
  half the monitor wide, so they are not maximized (normal frame and
  caption, like a window snapped to half the screen on Windows) and
  don't change the work area (expected, not tested).
- The work area keeps the monitor's origin; Wayland doesn't say where the
  window is on the output, and Win32 places the maximized window there.
- The work area stays after the window is restored or closed.
- The half-monitor check is a heuristic: a maximized window on a
  monitor with panels taking half of it or more would be restored.
- Applications are not sent `WM_SETTINGCHANGE` (`SPI_SETWORKAREA`).
- No Wine test (the work area comes from the compositor).

## How to test (Inventor flake)
Add `"winewayland-maximized-work-area"` to `wineCandidates`. Inventor
tiled or maximized: no light stripes at the window edges, the status bar
and the right end of the ribbon are visible, and the browser and the
graphics area fill the window.
