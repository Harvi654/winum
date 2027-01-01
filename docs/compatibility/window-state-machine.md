# The states of a window

[Guide](README.md) · [Review of step31](review-step31.md) · [The test](../wine-repro/winewayland-window-states/README.md)

Under Windows the program decides whether its window is maximized, minimized or fullscreen. Under Wayland it can only ask, and the compositor decides. So the same state is kept in three places, and a fault is mostly a moment in which they don't agree.

| Kept as | Where | Who changes it |
| --- | --- | --- |
| **Windows state** | WS_MAXIMIZE, WS_MINIMIZE, WS_VISIBLE and the rectangle of the window | the program, and the driver after an answer |
| **Wine's `window.state`** | winewayland, made from the above by wayland_win_data_get_config() | each change of the position |
| **The compositor's state**, as Wine knows it | `requested` (arrived), `processing` (a thread works on it), `current` (acknowledged) | xdg_toplevel configure, and the commit after it |

"Fullscreen" isn't a state of Windows. Wine takes a window for one if it covers the monitor.

## How one change goes

1. The program changes the window. The driver compares `window.state` with `current.state`, and asks only for what differs.
2. The compositor answers with a configure: a state and a size. It may say no, or send one without being asked.
3. wayland_configure_window() gives that to the window: WS_MAXIMIZE and the size.
4. The next commit acknowledges it, and `requested` has become `current`.

**Between 1 and 4 `current` is old.** Two of the faults below have that reason.

## The patches

| Nr | Patch | What it does to the states |
| --- | --- | --- |
| 95 | winewayland-keep-compositor-fullscreen, krokosik | step 1: asks to leave fullscreen only if Wine had asked for it. So a fullscreen that the user has set with a key stays |
| 96 | winewayland-captioned-not-fullscreen, krokosik | step 1: a window with a caption and a sizing border isn't fullscreen because it covers the monitor |
| 98 | winewayland-maximized-work-area, krokosik | step 3: the size of the answer is the work area, and the frame lies outside of it, as on Windows. An answer "maximized" that isn't larger than half of the monitor in both directions isn't taken as maximized |
| 138 | [winewayland-ack-order](../../patches/candidates/winewayland-ack-order/README.md) | step 4: an older answer isn't acknowledged after a newer one |
| 159 | [winewayland-initial-state-v2](../../patches/candidates/winewayland-initial-state-v2/README.md) | before step 1: a new window asks before its first commit, so it is never shown in another state first |
| 160 | [winewayland-maximized-size-limits](../../patches/candidates/winewayland-maximized-size-limits/README.md) | step 1: a maximized window has no fixed size, or KWin doesn't let it go back |

They don't contradict each other: 95, 96 and 159 are about what is asked, 98 and 138 about the answer, 160 about a limit that made a question useless. Only 98 is built on lines of another one, 95. Read, and the steps below were run with all of them.

## The transitions

Measured 2027-01-01 with step32 and [win32u-one-mode-position](../../patches/candidates/win32u-one-mode-position/README.md), 1280x800, no panel, scale 1, no graphics card. N normal, M maximized, F fullscreen, T tiled. KWin is 5.27.11 and nested, **not the KWin 6 of a real Plasma.** "Steps" are those of [window-states](../wine-repro/winewayland-window-states/README.md).

| From, to (steps) | The program wants | The compositor's state | Wine at the end | Size at the end |
| --- | --- | --- | --- | --- |
| Normal, normal (1, 2) | normal | N | normal | the one of the program. sway with tiles: T, the window gets the tile, and a later size of the program is kept inside of it |
| Maximize, **maximized** (3, 7, 17) | maximized | M in KWin, Weston, labwc | maximized | -8,-8 1296x816 for a screen of 1280x800, as on Windows |
| Maximize, **refused** (3, 7, 9, 11, 16, 17) | maximized | N in sway with floating windows | **normal, WS_MAXIMIZE is taken away** | **stays -8,-8 1296x816.** The old size is lost, also for a later restore (4) |
| Maximize, **tiled** (3, 7, 9, 11, 16) | maximized | T in sway with tiles | normal | the size of the tile, 1280x800, but at -8,-8 |
| Maximized, normal (4, 12, 18) | normal | N | normal | the old place and size |
| Maximize a window of a fixed size (20) | maximized | M in Weston and labwc. **N in KWin and sway** | the same. Refused: normal | refused: stays -3,-3 1286x806 |
| Maximize and restore at once (15) | normal | **M** | **maximized** | of a maximized one. sway: normal, as it never says M |
| Restore and maximize at once (16) | maximized | **N** | **normal** | of a maximized one |
| Fullscreen, **fullscreen** (22, 24, 28) | the size of the monitor | F. sway, step 24: first N, and nothing more in the time of the step | fullscreen | the monitor |
| Fullscreen, normal (23) | a smaller window | N | normal | the one of the program |
| Large, with a caption (30) | normal | N, never asked | normal | the one of the program |
| Minimize a normal window (5) | minimized | Weston, sway with tiles: no answer. **KWin, labwc, sway floating: a configure without a request** | minimized, or **it comes back at once** | its old one |
| Minimize a maximized one (8) | minimized | no answer, in sway floating as above | minimized, and maximized again after it (9) | right |
| Minimize a fullscreen one (25) | minimized | as 5, but sway is right | as 5 | as 5 |
| Hidden, visible (11, 14, 28) | the state before | the same, with a new surface | the same. In sway a maximized one is refused again | the same |
| To another monitor (32 to 35, two monitors) | normal, maximized there, back | N, M, N | right, in KWin and Weston | 632,-8 656x616 for a monitor at 640,0 with 640x600 |
| Mode changed while normal or fullscreen (32, 35 to 38) | unchanged | N, F | unchanged | the one of the program. A fullscreen window is stretched |
| Mode changed back while maximized (34) | maximized | M, no new answer | maximized | **stays as for the small mode,** -87,-7 974x614 |
| Scale or DPI changed | | | | **not run.** Needs 1.25 or 1.5, [planned](testing-nvidia-hyprland.md) |

Wine 11.23 has every fault of this table too, in the same steps, but for the size of sway in tiles at -4,-4. In sway with floating windows it has one more: it asks for fullscreen in place of maximized after the refusal, and at the end of step 16 the window is maximized and the compositor has it in fullscreen. Patch 96 ends that.

## What isn't right, and why

| | Reason | Measured | An idea, **not done** |
| --- | --- | --- | --- |
| **a.** A window minimized by its program comes back | wayland_configure_window() takes each configure of a minimized window for a restore. KWin, labwc and sway send one because the window isn't active any more | the configure and SC_RESTORE are in the log. That "not active" is why it is sent: **[?]** | only a configure with the state "activated" restores it. Has to be seen in KWin 6 and Hyprland first, as a window that never comes back is worse |
| **b.** Two changes at once, the second is lost | the second is compared with `current`, which is old, so nothing is asked | yes, in all four compositors | remember what was asked last, and compare with that |
| **c.** A window of a fixed size isn't maximized in KWin and sway | the limits are taken back, but count only from the next commit | KWin: the answer comes before the commit. sway: **[?]**, it refuses all of them | a commit between the two |
| **d.** Refused, and the size stays | only WS_MAXIMIZE is taken away | yes, sway | [A or B](../wine-repro/winewayland-max-place/README.md#two-ways-to-correct-it), after Hyprland |
| **e.** The mode goes back, a maximized window stays small | the compositor sees no change, so it sends nothing | yes, in KWin and Weston | none. What Windows does isn't measured |

None of them was seen by the maintainer in a program, but **a** is like the open point "a maximized window that its program minimizes comes back". They are faults of Wine 11.23 and not of the combined build. **a, b and c can be corrected with a few lines each.** That waits for the reviewer and for Hyprland, because all three change what is asked for and when.
