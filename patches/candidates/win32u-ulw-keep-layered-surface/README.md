# Candidate: win32u-ulw-keep-layered-surface

Status: L0 (built in the Inventor flake on wine-11.23 with the Wayland
candidates, 2026-12-18). Reproducer fixed; Inventor 2027 on Hyprland
(scale 1.25): Extrude and Fillet panels show their shadows, no black bars
(user check, 2026-12-18).

## Problem
Inventor 2027 on the Wayland driver (Hyprland, scale 1.25): the WPF
panels (Extrude, Fillet, ...) have solid black bars on their left and
right edges where Windows draws a soft shadow. The bars above and below
the panel look right.

## Cause
The shadows are four separate windows owned by the panel (`HwndWrapper`,
style `0x96080000`, ex style `WS_EX_LAYERED | WS_EX_TOOLWINDOW`), drawn
with `UpdateLayeredWindow` and per-pixel alpha (`GetLayeredWindowAttributes`
fails for them). The left and right ones are 6 pixels wide and as tall as
the panel.

win32u rounds a window's surface rect up to 128 pixels and re-creates
the surface when the window's size passes that rect. When that happens
in `SetWindowPos` (not in `UpdateLayeredWindow`), `get_window_surface()`
saw no layered attributes (the window uses `UpdateLayeredWindow`, not
`SetLayeredWindowAttributes`) and created an opaque surface:

- the driver surface is not layered, so winewayland uses
  `WL_SHM_FORMAT_XRGB8888`;
- `apply_window_pos()` copies the old pixels into it, and premultiplied
  black with alpha becomes opaque black;
- the part past the old contents keeps the initial white fill;
- the alpha mask is dropped, so the next re-creation stays opaque too.

The window stays like that until the application calls
`UpdateLayeredWindow` again. The vertical shadow strips are
6 x panel height, so they cross a 128-pixel row when the panel grows;
the horizontal ones (panel width x 7) do not, which is why only the side
bars were black.

The bug is in win32u, so it affects every driver that has layered
surfaces. Only the Wayland driver was observed.

## Fix
In `get_window_surface()`, if the window's current surface was set up by
`UpdateLayeredWindow` (it has an alpha mask) and the window is still
`WS_EX_LAYERED`, the new surface is created layered too. The old
contents are copied into it (anchored top left, the rest transparent),
and the colour key and alpha mask are kept.

## Reproducer
`ulwtest.c` in this folder, built with MinGW or zig
(`zig cc -target x86_64-windows-gnu ulwtest.c -o ulwtest.exe -luser32 -lgdi32`),
run as `wine ulwtest.exe 20 dpi resize` (seconds to stay open,
per-monitor DPI aware, do the resize step). It does:

1. Create a 6x300 `WS_EX_LAYERED | WS_EX_TOOLWINDOW` popup.
2. Draw it with `UpdateLayeredWindow` (`ULW_ALPHA`, premultiplied black
   with alpha 20..120) and show it.
3. `SetWindowPos(..., 6, 450, SWP_NOMOVE | SWP_NOZORDER)`.

Unpatched on winewayland (Hyprland, 2026-12-17), the strip turns opaque
black, with a white block where it grew. Its other strips (the shadows of
a test panel, never resized) stay translucent. Expected on Windows: the
strip stays translucent (not yet measured).

## Limits / open
- Separate issue, seen with and without this patch: at fractional scale,
  a 1 pixel light line can show along the right or bottom edge of a
  small layered or popup window (the reproducer's strips and test
  panel). It is probably the white initial fill of the 128-pixel-rounded
  buffer, sampled when the compositor scales the window's edge.
- What Windows shows in the part of the window past the last
  `UpdateLayeredWindow` bitmap is not measured. The patch leaves it
  transparent.
- No Wine test yet. A test would need to read back the pixels of a
  layered window (screen DC with `CAPTUREBLT`), which Wine cannot do on
  every driver.

## How to test (Inventor flake)
Add `"win32u-ulw-keep-layered-surface"` to `wineCandidates`. Open
Extrude or Fillet: the panel edges show a soft shadow (or nothing), not
black bars.
