# Candidate: winewayland-initial-toplevel-scale

Status: L0 pending (applies last, after the other Wayland candidates
and `win32u-swapchain-presenter-thread`, on wine-11.23; built in a local
build tree). Harness `frametest` and Inventor end to end (test log).

## Problem
Inventor 2027 on the Wayland driver (Hyprland, output scale 1.25):
floating the main window (Hyprland's float toggle) makes it larger than
the screen; its title bar is above the top edge, and the WebView of the
Home page fills only part of it.

## Cause
A new toplevel's surface starts at scale 1.0
(`wayland_surface_make_toplevel()`), and gets its real scale only from
the compositor's `wp_fractional_scale_v1.preferred_scale` event.
Hyprland sends the first `xdg_toplevel.configure` before that event.
The window then commits its first size at scale 1.0: Inventor restored
its window at 1902x2142 (physical pixels), and the driver set the
viewport to 1902x2142 *logical* pixels, 1.25 times too large. The next
commit, after `preferred_scale(150)`, had the right size, 1522x1714.
Hyprland keeps the first committed size as the size a window gets
when it is floated, so the float toggle restored 1902x2142.

This was hidden before `winewayland-maximized-work-area` v5: Hyprland
maximized the window again on every float, so it never floated.

## Fix
Start a toplevel at the scale it will most likely get: the last scale
the compositor preferred for any surface of this process, or, before
there is one, the scale of the outputs when they all have the same one
(the longer side of the output mode over the longer logical side,
rounded to 120ths like the protocol's scales). A compositor that
prefers another scale corrects it with `preferred_scale` as before; if
the guess was right, that event changes nothing.

## How it was found
`tools/wayland-harness/inventor/e2e.sh` (without the second window,
after a run that closed Inventor at half width) showed `float
1902x2142` and `home=0.71`. With `WAYLAND_DEBUG=client`:

```
xdg_toplevel#35.configure(3072, 1728, ...)
 -> wp_viewport#46.set_destination(1902, 2142)
wp_fractional_scale_v1#36.preferred_scale(150)
 -> wp_viewport#46.set_destination(1522, 1714)
...
(float toggle)
xdg_toplevel#35.configure(1902, 2142, ...)
```

## Test log
- 2026-12-21, harness, `frametest` (900x700 window): first commit now
  `set_destination(720, 560)` before `preferred_scale(150)` (was the
  physical size); `custom remote`, `custom remote lazy`, `remote lazy`,
  `custom remote lazy busy`, `custom`, `dpi custom remote lazy`: GL
  child drawn in every step, floating 720x560.
- 2026-12-21, Inventor flake (result-wl-25, all candidates), harness
  `inventor/e2e.sh`: alone after a run that closed Inventor at half
  width (the case above): `float 1522x1714`, inside the screen, Home
  page drawn; with a second window, alone and maximized at start: all
  steps drawn, hover 0.2 s from 2-3 s after the Home page.

## Limits / open
- With outputs at different scales and no surface shown yet, the guess
  stays 1.0 as before.
- Not a Windows API behaviour, so there is no Wine test; the harness
  checks it.

## How to test (Inventor flake)
Add `"winewayland-initial-toplevel-scale"` at the end of
`wineCandidates`. Close Inventor while tiled at half the screen, start
it again and float it: it floats at the size it had, inside the screen.
