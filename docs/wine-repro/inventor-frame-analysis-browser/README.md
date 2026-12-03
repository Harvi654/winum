# Inventor Frame Analysis browser not repainted (not a Wine 11.23 regression)

Inventor 2027, entering Frame Analysis: the model browser on the left is
not repainted until the main window is minimized and maximized; entering
an existing study again leaves it empty until View > User Interface >
Reset UI. First reported against winum-11.23-1.

**Result (maintainer, 2026-12-03):** it happens only with Graphics Driver
= DirectX 12, the same on winum-11.22-3 and winum-11.23-1; with DirectX 11
both work. Not a Wine 11.23 regression. Tracked as Inventor issue #64. No
build or bisect was run.

## Analysis kept for reference (wine-11.22..wine-11.23, no builds)

- `8bc4cedf` (style helpers in `server/window.c`): read line by line.
  Every place where the expression changed beyond a helper substitution
  is one of the ten places `server-restore-ancestor-visibility` v2
  restores; no further missing place was found. The follow-up refactors
  `5a938d96` (styles in shared memory), `36d099b4`, `251a7bd9` and
  `329fcd6e` are semantically equivalent.
- winum series: `server-mousemove-on-show-hide` still calls the local
  `is_visible()` after the rebase (`old_visible != is_visible( win )` in
  the `set_window_pos` handler), but it only schedules a synthetic
  WM_MOUSEMOVE, not painting.
- Candidates that were ranked for a bisect, kept in case a similar
  repaint problem shows up with DirectX 11 or after 11.23:
  1. `73f7ca40` (X windows without a background pixel; winum's
     `winex11-shape-alpha-xwayland` v2 restores it only for depth-32
     visuals) - exposed areas stay unpainted until a full expose/flush.
  2. `94caeaf7` (driver DC coordinates in raw monitor DPI) with
     `37e41e51` (children's monitor DPI and scale synced on reparent and
     toplevel moves) - relevant with display scaling and docked panes
     that are reparented.
  3. `c9afae15` (an empty surface clip region now clips everything
     instead of nothing), `f564d3ba` (clip in `client_surface_present`).
- Revert check on Wine 11.23 with the series' server, win32u and winex11
  patches: `c9afae15`, `f564d3ba`, `37e41e51` and `94caeaf7` revert
  cleanly; `73f7ca40` conflicts with `winex11-shape-alpha-xwayland`
  (use the all-visuals variant A of 2026-11-29 instead) and `d1958477`
  conflicts in the protocol files.

Since the problem is tied to DirectX 12, the next place to look is the
D3D12 presentation path (vkd3d-proton swapchain on a child window of the
main window), not wineserver's visibility code.
