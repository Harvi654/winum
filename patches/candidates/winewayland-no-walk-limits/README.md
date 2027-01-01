# More than 32 or 64 windows that own each other

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md), not in patches/series, not in step24. Answers R127 of the [review of step16](../../../docs/compatibility/review-step16.md).

In plain words: a window that belongs to another one, which belongs to another one, and so on, was followed only for 32 or 64 steps. After that it lost its place or wasn't seen. No program is known to have such a row.

## All walks of the Wayland driver

| Function | goes along | limit in step24 | now | why it ends |
| --- | --- | --- | --- | --- |
| get_next_owner(), for get_visible_owner(), get_known_owner() and update_owned_windows() | the owners, as the server has them, and their toplevels | none | the same | a mark that moves on after 1, 2, 4... owners is met again in a circle |
| wayland_win_data_get_parent() | the owners, as the driver has read them | **64** | none | the same mark |
| get_toplevel_below() | the subsurfaces, from the inner one to the outer | **32** | none | the links make no circle, see the next line |
| wayland_win_data_break_owner_circle() | the same | none | the same | it looks at each link, with the lock held, before it is made |
| wayland_win_data_update_parent() | the parents that the compositor was told | none | the same | it takes a link away that would close a circle |

## Measured

[owner-depth](../../../docs/wine-repro/winewayland-owner-depth/README.md), 2026-12-31, x86_64:

| | step24's code | with the patch |
| --- | --- | --- |
| a dialog, and owners that were never shown: 0 to 63 | right | right |
| **64, 65,** 128 | the compositor isn't told a parent | right |
| popups on each other, 0 to 31 | right | right |
| **32, 33,** 48, 64, 65 | the last window isn't seen | right |

KWin 5.27.11 and Weston 13, where they were run: 128 in KWin only, popups above 40 in KWin only.

## Validation

| Level | |
| --- | --- |
| L0 | applies with --fuzz=0, the driver builds here without a warning. The full build is step25, run 53054784266, both architectures |
| L1 | nothing to measure, the driver has no counterpart |
| L3 | the table. owner-circle 5 of 5 (KWin, Weston), dialog-owner 13 of 13 (Weston), owner-stress with four threads (KWin) and one (Weston) ends and nothing is left |
| L4 | **right in Inventor and AutoCAD with step26,** KDE, kwin 6.8.4, radv, 2027-01-01. Nothing was tried for this fault alone |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->
