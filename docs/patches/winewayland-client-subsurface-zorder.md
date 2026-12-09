# winewayland-client-subsurface-zorder.patch

<!-- winum-test: l3-only: the Wayland driver has no Windows counterpart; Windows behaviour measured with present-stack-vk, reproducer and protocol check in docs/wine-repro/winewayland-cad -->

*Status page. Levels as in winum's AGENTS.md. "Not recorded" means no result was written down, not that the check failed.*

- **DLL:** `winewayland.drv`
- **Origin:** written for winum, 2026-12-09 (Claude), from the AutoCAD
  2027 investigation on Wayland
- **In winum:** candidate, `patches/candidates/winewayland-client-subsurface-zorder/`;
  not in `patches/series`

## Problem as the user saw it

AutoCAD 2027 with DirectX 12 (vkd3d-proton) under Wine's Wayland driver,
KDE Plasma 6: an orbit (Shift + middle button drag) shows no intermediate
frames; the view jumps to the final position after the release. Inventor
2027 on Wayland shows a similar jumping orbit (not yet traced).

## Cause

During the orbit AutoCAD creates a child window over the drawing view
and presents the orbit into a new swap chain on it. winewayland shows a
child window's Vulkan or OpenGL output through a *client surface*, a
`wl_subsurface` of the toplevel window's `wl_surface`.
`wayland_surface_reconfigure_client()` (`dlls/winewayland.drv/wayland_surface.c`)
called `wl_subsurface_place_above(client, toplevel surface)` on every
reconfigure, and win32u reconfigures client surfaces on every present
(`client_surface_update()` and `client_surface_present()` in
`dlls/win32u/window.c`, from `win32u_vkQueuePresentKHR`). Placed above its
parent, a subsurface goes below all its siblings, so the client
subsurfaces were stacked by the order of their last presents, not by the
windows' z-order. The orbit frames reached the compositor (40 buffers
during one orbit) under the drawing view's subsurface, which kept its last
frame. Owned windows (popups) were placed above the owner's own client
surface only (`wayland_surface_reconfigure_subsurface()`).

Upstream Wine master (`00bebd7f54`, 2026-12-08) has the same code.

## The fix in plain words

The client subsurfaces of a toplevel window are stacked like Windows
paints the windows: bottom sibling first, each window below its own
children, the lowest directly above the toplevel window's surface. The
subsurfaces of windows owned by the toplevel go above the topmost client
subsurface. This is redone only when something that can change the order
happened (a z-order change, a window shown or hidden, a client surface
created or removed); on other presents it costs a lock and a compare.
The window list is read from win32u before the driver's window-data lock
is taken, and a list that is out of date when the lock is held is
dropped.

Two faults of vanilla Wine 11.23 that lie on the same paths are removed
(v2, found with `present-churn-vk` after the cross review): the driver no
longer asks win32u to update client surfaces while it holds its
window-data lock (a thread presenting with Vulkan takes the locks in the
other order; vanilla hung), and a subsurface made for an earlier surface
of its parent window is never used again but made anew (a request on it
ends the Wayland connection - probably AutoCAD's issue 1).

## Wine test

None: winewayland has no test suite and no Windows counterpart. The
Windows behaviour is measured with `present-stack-vk auto` (dual boot,
Windows 10, the maintainer's exception for Vulkan child-window tests,
2026-12-08). The Wine side is checked with the same program in two ways:
on the maintainer's KDE desktop (manual, colour seen), and automatically
under a headless Weston with lavapipe, where `wl-stack.py` replays the
subsurface requests of the `WAYLAND_DEBUG` stream
(`scripts/test-wayland-zorder.sh`).

| B placed | Windows 10 | winewayland vanilla | candidate |
|---|---|---|---|
| created after A (below it) | A | A | A |
| `raise` (HWND_TOP) | B | A | B |
| `nested` (child of A) | B | A | B |

## How it was found

```bash
WINEDEBUG=+timestamp,trace+waylanddrv,trace+fps WAYLAND_DEBUG=1 wine acad.exe 2> orbit.log
```

`present-gaps.py` and `wl-stack.py` in `docs/wine-repro/winewayland-cad/`
(README there, "Cause of issue 6 found" and "Deviation confirmed").

## Validation

| Level | Result | Date |
| --- | --- | --- |
| L0 | v1: trial series (winum-11.23-2 trial) + candidate, both architectures, `--fuzz=0`: [run 48206291192](https://github.com/Harvi654/winum/actions/runs/48206291192), passed; binary SHA-256 `0a444f79...ecd51c6183b`.  v2: passed 2026-12-09, [run 48222530332](https://github.com/Harvi654/winum/actions/runs/48222530332). | 2026-12-09 |
| L1 | none (`l3-only`, reason above) | - |
| L2 | v1: [run 48208057422](https://github.com/Harvi654/winum/actions/runs/48208057422): user32 and win32u paired under Xvfb (X11 driver - the patch is not exercised there, the run shows the rest of the series is unchanged), 56 units, and `user32:win`, `user32:msg`, `win32u:win32u` paired under winewayland (headless Weston), six units; no new failures. The compositor (Weston 15.0.1) ended on an internal assertion during those Wayland units in both variants, so they ran partly without one; since v2 the runner starts a fresh Weston for each step and reports such an end with the step. v2: [run 48232135746](https://github.com/Harvi654/winum/actions/runs/48232135746), 56 X11 units: no regression, nothing fixed. Wayland units: Weston 15.0.1 ended on its assertion in 4 of 6 baseline and 3 of 6 candidate units, so the pairs are not comparable; the one "regression" (`user32.i386.win`, `test_SC_SIZE`, an interactive move by SC_SIZE did not move the window) is in a unit whose baseline lost its compositor and the candidate's did not. | 2026-12-09 |
| L3 | `present-stack-vk`, local and CI: vanilla A, A, A; v1 and v2 A, B, B (Windows: A, B, B); 8-10 `place_above` per run instead of 37-39. `present-churn-vk`, local: vanilla and v1 hang (lock inversion) or make Weston abort (request on an orphaned subsurface); v2 normal in 9 runs, no invalid request. CI v2, same run (Weston 15.0.1, lavapipe): `present-stack-vk` baseline A/A/A, v2 A/B/B; `present-churn-vk` baseline sends `place_above` from an orphaned subsurface (`wl_subsurface#31.place_above(wl_surface#67)`) and Weston aborts in `subsurface_set_position` (`sub->parent`), v2 383 steps, 2741 presents, no invalid request. KDE (maintainer): pending | 2026-12-09 |
| L4 | AutoCAD 2027 (DirectX 12, vkd3d-proton) orbit, zoom, command line, dynamic input, second drawing; Inventor 2027 on its Wayland copy, DirectX 11 and 12: pending | - |
| Cross review | v1: Codex, hold - two blockers ([review](../../patches/candidates/winewayland-client-subsurface-zorder/cross-review-2026-12-09.md)); v2 answers them (candidate README); v2 review pending | 2026-12-09 |

## Open points

- The stacking serial is global: after a z-order change anywhere in the
  process each toplevel with client surfaces restacks once on its next
  update; the frequency during an AutoCAD orbit is not measured.
- Client surfaces that win32u keeps unused stay where they are, or are
  restacked as the window's client surface until replaced (possibly
  AutoCAD's issue 2, not checked).
- Whether v2 removes AutoCAD's issue 1 (`wl_subsurface ... no parent`)
  is a hypothesis for the L4.

## Notes for a Wine bug report

Under the Wayland driver, a window with a Vulkan swap chain whose child
window (or a sibling raised with `SetWindowPos(HWND_TOP)`) also presents
with Vulkan: Windows shows the child (or the raised sibling) on top; Wine
shows the window that presented last at the bottom, so the child stays
hidden. Steps: `present-stack-vk.exe manual raise` / `manual nested`
(public source in this repository), press Space: Windows shows green and
blue over red, Wine keeps red. Cause in words: the driver places each
client subsurface directly above the toplevel surface on every present.

Two more reports, same driver, found while testing (`present-churn-vk`,
public): (1) a window whose surface changes between a managed toplevel and
a subsurface, while a child window presents with Vulkan from another
thread, can deadlock the process - the driver calls win32u's
`update_client_surfaces()` holding its window-data lock, the presenting
thread holds win32u's surfaces lock and waits for that lock; (2) an
owned popup whose owner's surface was made again keeps its subsurface of
the destroyed surface and sends `set_position`/`place_above` on it, which
ends the connection (Weston aborts, KWin reports `no parent`).

## History

- v1 (2026-12-09): first version.
- v2 (2026-12-09): after Codex's cross review - client subsurfaces made,
  used and destroyed under the win_data mutex; owned subsurfaces of an
  earlier owner surface made again and never used; owned windows
  restacked with their owner instead of placed on their own reconfigure;
  stale or inconsistent snapshots dropped; iterative tree walk; no
  `update_client_surfaces()` under the mutex (deadlock in vanilla too).
