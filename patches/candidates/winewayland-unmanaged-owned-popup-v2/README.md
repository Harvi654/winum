# Candidate: winewayland-unmanaged-owned-popup-v2

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23, also with the other winewayland candidates), not yet tested.
Replaces `winewayland-unmanaged-owned-popup` (v1); use one, not both.

## Problem
v1 fixed the owned popups without a caption (sketch dimension box, WPF
shadow lines). Inventor's floating property panels ("Properties" for
Extrude, Fillet, Hole) still opened in the middle of the screen under
Hyprland instead of where Inventor puts them.

## Cause
The panels are MFC mini frames: `Afx:MiniFrame`, style `0x95c00100`
(popup, caption, no `WS_SYSMENU`, no `WS_THICKFRAME`), owned by the main
frame. v1 kept every window with `WS_CAPTION` managed, so the panel was
an `xdg_toplevel` and the compositor chose its place.
Once such a panel is a subsurface, dragging its caption sends `SC_MOVE`,
and `WAYLAND_SysCommand()` returned 0 ("handled") for every window,
although it can only start `xdg_toplevel_move`; nothing moved.

## Fix
- The unmanaged rule now covers an owned `WS_POPUP` without
  `WS_THICKFRAME` and `WS_EX_APPWINDOW`, unless it has both a full
  caption and `WS_SYSMENU` (a normal dialog, e.g. a file dialog, which
  stays a toplevel). Shadows have `WS_SYSMENU` but no caption and stay
  unmanaged as in v1.
- Owned windows that are not popups are covered too when they have no
  caption at all: Inventor's own file dialog is a borderless WPF window,
  style `0x16080000` (no `WS_POPUP`, no caption, `WS_SYSMENU`), owned by
  the main frame, 424x528; Hyprland centered it as a floating toplevel.
- Unlike v1, the rule needs a visible owner and does not apply to
  fullscreen windows (review: forms owned by a hidden application window,
  e.g. Delphi VCL, and owned borderless fullscreen windows would
  otherwise become subsurfaces of an unmapped or unrelated surface).
- `WAYLAND_SysCommand()` returns 0 only for toplevels; for other windows
  it returns -1, and win32u runs its own move/size loop, which moves the
  subsurface through `SetWindowPos`.

- `wayland_surface_reconfigure_subsurface()` no longer places the
  subsurface right above its owner on every reconfigure. That put a moved
  panel at the bottom of the owner's subsurfaces, below the client
  surface of the 3D view: measured in KWin (2026-12-16), after dragging
  the Fillet panel over the view it was invisible although its Win32 rect
  had moved. A new subsurface is placed above its siblings by Wayland;
  client surfaces still go right above the owner when reconfigured.
- `WAYLAND_WindowPosChanged()` applies a subsurface's new position at
  once when its contents still match its size: win32u doesn't always
  repaint a moved window, and the position was only applied on the next
  flush.

The approach follows a public description in the neutron-wine project
(owned windows as subsurfaces, system command handed back to win32u);
the code is our own and smaller.

## Limits / open
- The stacking order of unmanaged windows among themselves is their
  creation (or last show) order, not the Win32 z-order: raising one of
  two overlapping panels doesn't restack them (review: mirror it by
  placing the subsurface relative to its nearest unmanaged Win32
  neighbour of the same owner when `SWP_NOZORDER` is not set).
- Other owned popups with a caption but no system menu also become
  unmanaged: progress or "please wait" dialogs, frameless Qt/WPF owned
  windows. They are then placed by the application over their owner
  (as on Windows) but cannot leave the owner's window.
- A panel can't leave its owner's window: Hyprland clips the subsurfaces
  of a tiled window to the tile. If that matters, a later change could use
  xdg_popups for panels of tiled owners.
- The panel moves with its owner when the owner moves; its Win32 position
  is not updated then (as for all unmanaged windows).
- No Wine test: management is a driver decision; `SC_MOVE` handling
  only changes for non-toplevel Wayland surfaces.

## How to test (Inventor flake)
Replace `"winewayland-unmanaged-owned-popup"` with
`"winewayland-unmanaged-owned-popup-v2"` in `wineCandidates`. Open
Extrude: the "Properties" panel appears where Inventor places it (not in
the middle), no separate "Properties" entry in `hyprctl clients`; drag
it by its tab: it follows the pointer; the file dialog still opens as
its own window; dimension box and shadow lines as with v1.
