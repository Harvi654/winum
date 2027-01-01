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

**Between 1 and 4 `current` is old.** Two of the faults below had that reason. Since step34 the driver also keeps `asked_state`, what it has asked for last, and knows of each config whether it was sent before that. [What the order can't tell](../wine-repro/winewayland-config-order/README.md).

## The patches

| Nr | Patch | What it does to the states |
| --- | --- | --- |
| 95 | winewayland-keep-compositor-fullscreen, krokosik | step 1: asks to leave fullscreen only if Wine had asked for it. So a fullscreen that the user has set with a key stays |
| 96 | winewayland-captioned-not-fullscreen, krokosik | step 1: a window with a caption and a sizing border isn't fullscreen because it covers the monitor |
| 98 | winewayland-maximized-work-area, krokosik | step 3: the size of the answer is the work area, and the frame lies outside of it, as on Windows. An answer "maximized" that isn't larger than half of the monitor in both directions isn't taken as maximized |
| 138 | [winewayland-ack-order](../../patches/candidates/winewayland-ack-order/README.md) | step 4: an older answer isn't acknowledged after a newer one |
| 159 | [winewayland-initial-state-v2](../../patches/candidates/winewayland-initial-state-v2/README.md) | before step 1: a new window asks before its first commit, so it is never shown in another state first |
| 160 | [winewayland-maximized-size-limits](../../patches/candidates/winewayland-maximized-size-limits/README.md) | step 1: a maximized window has no fixed size, or KWin doesn't let it go back |

| 171 | [winewayland-quick-state-changes-v2](../../patches/candidates/winewayland-quick-state-changes-v2/README.md), version 1 in step34 | step 1: looks at what was asked for too. Step 3: an answer that is older than the last request doesn't count |
| 172 | [winewayland-minimized-stays-v2](../../patches/candidates/winewayland-minimized-stays-v2/README.md), version 1 in step34 | step 3: a minimized window is restored only if it is activated. The state of an older config still counts |
| 173 | [winewayland-fixed-size-maximized-v2](../../patches/candidates/winewayland-fixed-size-maximized-v2/README.md), version 1 in step34 | step 1: the limits of the size are really gone before maximized is asked for |
| 174 | [winewayland-restored-config](../../patches/candidates/winewayland-restored-config/README.md), since step35 | step 3: the config that brings a minimized window back is used, and not only acknowledged |

The first six don't contradict each other: 95, 96 and 159 are about what is asked, 98 and 138 about the answer, 160 about a limit that made a question useless. Only 98 is built on lines of another one, 95. Read, and the steps below were run with all of them.

## The transitions

**This table is from before patches 171 to 173,** to show where the faults are. Measured 2027-01-01 with step32 and [win32u-one-mode-position](../../patches/candidates/win32u-one-mode-position/README.md), 1280x800, no panel, scale 1, no graphics card. N normal, M maximized, F fullscreen, T tiled. KWin is 5.27.11 and nested. **A real Plasma with KWin 6.8.4 has the same five faults,** and Windows 10 and 11 have none of them, [see there](../wine-repro/winewayland-window-states/README.md#a-real-plasma). "Steps" are those of [window-states](../wine-repro/winewayland-window-states/README.md).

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

| | Reason | State |
| --- | --- | --- |
| **a.** A window minimized by its program comes back | each config of a minimized window was taken for a restore. KWin and labwc send one because the window isn't active any more | **corrected in step34,** patch 172 |
| **b.** Two changes at once, the second is lost | the second was compared with `current`, which is old, so nothing was asked | **corrected in step34,** patch 171 |
| **c.** A window of a fixed size isn't maximized in KWin | the limits are taken back, but count only from the next commit | **corrected in step34,** patch 173 |
| **d.** Refused, and the size stays | only WS_MAXIMIZE is taken away. Measured in sway | open, [A or B](../wine-repro/winewayland-max-place/README.md#two-ways-to-correct-it), after Hyprland |
| **e.** The mode goes back, a maximized window stays small | the compositor sees no change, so it sends nothing. Measured in KWin and Weston | open. What Windows does isn't measured |
| **f.** SW_SHOWNORMAL of a minimized window that was maximized gives a maximized one | win32u handles it like SW_RESTORE. Windows gives a normal one | **corrected in step35,** [win32u-minimized-commands](../../patches/candidates/win32u-minimized-commands/README.md), [measured on Windows](../wine-repro/win32u-minimized-commands/README.md#windows) |
| **g.** Maximized or made fullscreen in the compositor while it is minimized, it comes back small for the program | the config that brings it back was only acknowledged | **corrected in step35,** patch 174 |

With step34 no step is wrong in KWin 5.27, labwc, Weston, and the maintainer's Plasma with KWin 6.8.4. sway has the same as before, and that is **d**.

They were corrected, and not only written down, because two things changed on 2027-01-01: Windows was measured, and the maintainer's own Plasma has them. They are faults of Wine 11.23 and not of the combined build. **They change what is asked for and when, so Hyprland has to be tested with them.**
