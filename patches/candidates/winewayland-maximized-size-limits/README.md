# A maximized window can be restored by its program

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md), not in patches/series, not in step24.

In plain words: if the desktop has no panel, or one that hides itself, a program couldn't make its maximized window normal again in KDE. The window jumped back.

## The problem

Found on 2026-12-31 with the tests for R149. Nobody has reported it. **step24 has it and Wine 11.23 doesn't,** for a window with a sizing border:

| KWin 5.27.11, no panel, `ShowWindow(SW_MAXIMIZE)`, 300 ms later `ShowWindow(SW_SHOWNORMAL)` | Wine 11.23 | step24 | with the patch |
| --- | --- | --- | --- |
| with a sizing border | 9 of 9 | **0 of 9**, after 1000 ms too | 5 of 5 |
| without one | **0 of 4** | 0 of 4 | 4 of 4 |

Weston and labwc don't have it.

win32u calls a window whose rectangle covers the monitor not resizeable. The driver gives such a window its size as the smallest and the largest one:

    -> xdg_toplevel.set_min_size(1280, 800)
    -> xdg_toplevel.set_max_size(1280, 800)
    ...
    -> xdg_toplevel.unset_maximized()
    xdg_toplevel.configure(1280, 800, ...)           still maximized

A maximized window with a sizing border is 8 pixels larger than the work area on each side, on Windows and with [win32u-padded-border](../win32u-padded-border-v2/README.md). Without a panel it covers the monitor, so it was always fixed. Wine 11.23 makes it 4 pixels larger, and after the second config its rectangle is moved, -4 to 1276, and doesn't cover the monitor anymore. So it escaped the fault by an error of its own. **With a panel** the window doesn't cover the monitor, and nothing is wrong.

## The fix

A maximized window gets no limits. The compositor decides on its size anyway. They are set again when it is a normal window.

## Validation

| Level | |
| --- | --- |
| L0 | the consolidated series applies with --fuzz=0, the driver builds here without a warning. The full build is step25, run 53054784266, both architectures |
| L1 | nothing to measure: Windows has no such limits |
| L2 | the driver has no tests |
| L3 | the table above. edge-drag 8 of 8 (KWin, Weston), on-screen 9 of 9, drag-release 4 of 4 and `again` 3 of 3 (KWin), dialog-owner 13 of 13, owner-circle 5 of 5 (Weston), popup-place the same as before |
| L4 | **right in Inventor and AutoCAD with step26,** KDE, kwin 6.8.4, radv, 2027-01-01. Whether it was tried with the panel hidden wasn't said |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- **A maximized window that a program minimizes comes back for the program, in KWin and labwc.** Wine 11.23 has the same, see [state-changes](../../../docs/wine-repro/winewayland-initial-state/README.md#open). With step24 this fault hid it in KWin without a panel: a program that restored its window then got a maximized one, and now a normal one.
- The L3 reproducers weren't run in KWin 6 and Hyprland. L4 was in KWin 6.8.4.
- Not tried: a panel that hides itself, a second monitor, another scale, a window that is fullscreen and maximized, sway.

## Notes for a Wine bug report

A window with a caption, WS_MAXIMIZEBOX and without WS_THICKFRAME, in KWin without a panel: SW_MAXIMIZE, wait, SW_SHOWNORMAL. It stays maximized. WAYLAND_DEBUG=1 shows the size limits before unset_maximized. On Windows it is restored.
