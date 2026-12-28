# Candidate: winewayland-scale-event-deadlock

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23, also with the other winewayland candidates). The bug is in
wine-11.23 and in Wine master (checked 2026-12-16), independent of the
other candidates.

## Problem
Inventor 2027 on the Wayland driver, with fractional scaling, sometimes
freezes for good: once after starting Extrude (the property panel stayed
blank), once right after closing the Extrude panel.

## Cause
A deadlock between two threads of the process (native stacks with
`eu-stack -p <pid>` while frozen):

- UI thread: `NtUserSetWindowRgn` -> `set_window_pos` ->
  `apply_window_pos` holds the user lock (`get_win_ptr`) while the window
  surface is flushed -> `wayland_window_surface_flush` ->
  `set_window_surface_contents` -> `wayland_win_data_get` waits for the
  win data mutex.
- Wayland event thread: `wp_fractional_scale_handle_scale` holds the win
  data mutex (`wayland_win_data_get`) and calls `update_client_surfaces`
  -> `NtUserGetAncestor` -> `user_lock`, which the UI thread holds.

Other threads then wait for the user lock as well. The scale event comes
when a surface gets its preferred scale (new window, output change), so
it only hits when that happens while another window changes its region
or position.

## Fix
`wp_fractional_scale_handle_scale()` stores the new scale and marks the
subsurface for reconfiguration with the win data locked, releases it, and
only then calls `update_client_surfaces()`.

## Limits / open
- `wayland_win_data_create_wayland_surface()` (window.c) also calls
  `update_client_surfaces()` with the win data locked when a surface
  changes role. Same lock order, so the same deadlock is possible there;
  not seen yet, not changed.
- No Wine test: a lock ordering race between the event thread and a
  window thread; a reproducer would need a compositor sending
  fractional scale events on demand.
- Bug report material for Wine: the two stacks above, compositor with
  fractional scaling (Hyprland, sway at 1.5).

## How to test (Inventor flake)
Add `"winewayland-scale-event-deadlock"` to `wineCandidates`; at a
fractional scale open and close property panels (Extrude, Fillet) a few
times: no freeze.
