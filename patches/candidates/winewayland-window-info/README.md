# Windows in several threads don't lock each other up

Status: **trial**, waits for review. Not in patches/series. In step6. After winewayland-dialog-parent-v2.

In plain words: the Wayland driver has a lock, and win32u has one. One thread held the first and waited for the second, another one held the second and waited for the first. Then all windows of the program stand still for ever. It needs a program with windows in more than one thread, and bad luck. Now the driver asks its questions first and takes its lock after that.

Found with owner-stress.exe and four threads, written for R86 of Codex's twelfth review.

## The two sides

- WAYLAND_WindowPosChanged() holds win_data_mutex and calls NtUserGetWindowLongW(), NtUserInternalGetWindowText(), NtUserGetLayeredWindowAttributes() and NtUserClipCursor(). They take the user lock.
- apply_window_pos() holds the user lock, calls update_surface_region(), which flushes the surface, and wayland_window_surface_flush() takes win_data_mutex.

Both are in Wine 11.23 as it is (window.c of the driver: wayland_win_data_get_config(), wayland_win_data_create_wayland_surface(); window.c of win32u: update_surface_region()). **Read there, not measured:** the packaged winum-11.23-2 doesn't load its Wayland driver in the container.

## Measured

[owner-stress.exe](../../../docs/wine-repro/winewayland-dialog-owner/README.md), 20 seconds, 4 threads, Weston:

| Build | hangs |
| --- | --- |
| pr14-core-9 | 2 of 2, at once |
| step3-edge | 1 of 1 |
| step4 | 1 of 1 |
| step5 | 1 of 3, the other two ended with a protocol error, see [dialog-parent-v2](../winewayland-dialog-parent-v2/README.md) |
| step6 | **0 of 8**, 5573 to 5930 steps, x86_64 and i686 |

- A build that reports when a lock of win32u is taken while the driver's mutex is held ([lock-audit](../../debug/winewayland-lock-audit/README.md)) named the places. After the patch none for the user lock and for the surfaces lock, with owner-stress, dialog-owner, frame-switch, edge-drag, drag-release and ancestor-clip. One is left: wayland_surface_get_rect_in_monitor() takes the lock of the displays. Whoever holds that one doesn't wait for a window (read in sysparams.c and display.c).
- A change of win32u instead, update_surface_region() without the user lock, was tried first. It made the hangs rarer and didn't end them.

L1: none possible, a lock of the driver.

## Open

- Inventor and AutoCAD weren't seen to hang this way. Whether one of the rare hangs was this isn't known **[?]**.
- Notes for a Wine bug report: two threads, each creates, moves and destroys windows; WAYLAND_WindowPosChanged against apply_window_pos.
