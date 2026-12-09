# winewayland: client subsurfaces in the Win32 z-order

Candidate, not in `patches/series`. Current version: **v2** (2026-12-09,
after Codex's cross review, [`cross-review-2026-12-09.md`](cross-review-2026-12-09.md)).
Page: [`docs/patches/winewayland-client-subsurface-zorder.md`](../../../docs/patches/winewayland-client-subsurface-zorder.md).
Investigation: [`docs/wine-repro/winewayland-cad/`](../../../docs/wine-repro/winewayland-cad/README.md)
(on `topic/winewayland-cad`), issue 6 and its handoff `HANDOFF-zorder.md`.

## What it fixes

Under Wine's Wayland driver a Vulkan (or OpenGL) child window is shown
through its own `wl_subsurface` of the toplevel window's surface (the
"client surface"). `wayland_surface_reconfigure_client()` placed every
client subsurface directly above the toplevel's surface - below all the
other client subsurfaces - on every reconfigure, and win32u reconfigures
on every present. The stacking followed the order of the last presents,
not the windows' z-order.

`present-stack-vk` (child A red, child B with the same rectangle and its
own swap chain), measured 2026-12-09:

| B placed | Windows 10 | winewayland, vanilla 11.23-2 trial | with the candidate (v1, v2) |
|---|---|---|---|
| created after A (below A in the z-order) | A | A | A |
| `raise`: `SetWindowPos(B, HWND_TOP)` | **B** | A | B |
| `nested`: B a child of A | **B** | A | B |

The candidate column comes from the automated L3 below (protocol stream,
headless Weston); on KDE it is the maintainer's L3.

AutoCAD 2027 presents its orbit into a new child window over the drawing
view, and under winewayland showed no intermediate frame (issue 6).

v2 also removes two faults the cross review pointed at, which exist in
vanilla Wine 11.23 too (`present-churn-vk`, below):

- **Deadlock.** A window whose surface changes role (toplevel <->
  subsurface) called win32u's `update_client_surfaces()` with the driver's
  `win_data_mutex` held, while a thread presenting with Vulkan holds
  win32u's `surfaces_lock` and waits for that mutex. Vanilla hung in 3 of
  4 runs (stacks: `update_client_surfaces` from `WAYLAND_WindowPosChanged`
  against `wayland_win_data_get` from `client_surface_present`). The
  fractional-scale handler did the same.
- **Requests on an orphaned subsurface.** An owned window kept the
  subsurface of its owner's previous surface when the owner got a new one
  (`wayland_surface_make_subsurface()` returned early for the same owner
  HWND); its next reconfigure sent `set_position` and `place_above` on it.
  Weston 13 aborts (`subsurface_set_position: Assertion 'sub->parent'
  failed`) and Wine exits. KWin answers such a request with a protocol
  error - probably AutoCAD's issue 1 (`wl_subsurface#47: error 0: no
  parent`), to be checked in the L4.

## What the patch does (v2)

- `wayland_surface_reconfigure_client()` only positions the subsurface;
  it no longer stacks it.
- `wayland_restack_client_surfaces(toplevel)` (window.c) takes one
  `NtUserBuildHwndList(0, toplevel, TRUE, ...)` snapshot of the window
  tree (siblings top first, each followed by its descendants) and the
  parents from `NtUserGetAncestor(GA_PARENT)`, and walks it without
  recursion into painter's order (siblings bottom first, each window
  before its own children). A parent that is not on the current path
  means the tree changed while it was read: nothing is applied and the
  next update tries again. Under the win_data mutex it then places every
  client subsurface of the toplevel above the previous one, the lowest
  above the toplevel's surface, and the subsurfaces of owned windows
  (`owner_hwnd == toplevel`) above the topmost client subsurface, bottom
  first in the top-level z-order, and commits the toplevel surface.
- It runs only when a global stacking serial is newer than the one the
  toplevel was last stacked for, and drops its work under the mutex if
  a newer snapshot was applied meanwhile or the toplevel got a new
  surface. The serial is raised by `WAYLAND_WindowPosChanged` without
  `SWP_NOZORDER` or with show/hide, by creating or destroying a client
  subsurface, and by a new client surface for a window. Callers:
  `wayland_client_surface_update()` (win32u calls it for each present and
  after each `WindowPosChanged`, under its `surfaces_lock`, without the
  win_data mutex), `set_client_surface()` (after the mutex is released),
  and `WAYLAND_WindowPosChanged()` for the owner or root, after the mutex
  is released.
- Client subsurfaces are created, positioned, stacked and destroyed only
  under the win_data mutex (`wayland_win_data_lock()` in
  `wayland_client_surface_attach()`).
- Each `wayland_surface` gets an `id` (a 32-bit counter); client and
  owned subsurfaces record the id of the surface they were made for.
  One made for an earlier surface is never positioned or stacked; a
  client subsurface is made again on its next attach, an owned window's
  on its next `WindowPosChanged`.
- An owned window's own reconfigure only positions its subsurface; a new
  subsurface starts above its siblings, and its z-order is kept by the
  owner's restack.
- `update_client_surfaces()` is no longer called with the win_data
  mutex held (role change in `wayland_win_data_create_wayland_surface()`,
  `wp_fractional_scale_handle_scale()`).

## Validation

| Level | Status |
|---|---|
| L0 | v1: passed 2026-12-09, trial series + candidate, both architectures, `--fuzz=0`, [run 48206291192](https://github.com/Harvi654/winum/actions/runs/48206291192). v2: passed 2026-12-09, [run 48222530332](https://github.com/Harvi654/winum/actions/runs/48222530332). Both apply with `--fuzz=0` to vanilla 11.23 and to the trial series; v2 winewayland.drv compiled locally (x86_64, no warnings). |
| L1 | none: no Windows counterpart for the Wayland driver; Windows behaviour from `present-stack-vk auto` (see the table). |
| L2 | v1: [run 48208057422](https://github.com/Harvi654/winum/actions/runs/48208057422), 56 X11 units and six Wayland units paired, no new failures (cross review). The compositor (Weston 15.0.1) ended on an internal assertion during those Wayland units in both variants, so they ran partly without one; since v2 the runner starts a fresh Weston for each step and reports such an end with the step. These X11 runs use the X11 driver, which the patch does not touch. v2: [run 48232135746](https://github.com/Harvi654/winum/actions/runs/48232135746), 56 X11 units: no regression, nothing fixed. Wayland units: Weston 15.0.1 ended on its assertion in 4 of 6 baseline and 3 of 6 candidate units, so the pairs are not comparable; the one "regression" (`user32.i386.win`, `test_SC_SIZE`, an interactive move by SC_SIZE did not move the window) is in a unit whose baseline lost its compositor and the candidate's did not. |
| L3 | Local, 2026-12-09 (Wine 11.23 + trial series, x86_64, Weston 13 headless, llvmpipe). `present-stack-vk` A/A/A vanilla, A/B/B v1 and v2. `present-churn-vk`: vanilla hangs (3 of 4) or makes Weston abort (both runs after the repaint step was added); v1 the same; v2 6 + 3 runs normal, no invalid request. CI v2, same run (Weston 15.0.1, lavapipe): `present-stack-vk` baseline A/A/A, v2 A/B/B; `present-churn-vk` baseline sends `place_above` from an orphaned subsurface (`wl_subsurface#31.place_above(wl_surface#67)`) and Weston aborts in `subsurface_set_position` (`sub->parent`), v2 383 steps, 2741 presents, no invalid request. CI v2, same run (Weston 15.0.1, lavapipe): `present-stack-vk` baseline A/A/A, v2 A/B/B; `present-churn-vk` baseline sends `place_above` from an orphaned subsurface (`wl_subsurface#31.place_above(wl_surface#67)`) and Weston aborts in `subsurface_set_position` (`sub->parent`), v2 383 steps, 2741 presents, no invalid request. Maintainer on KDE: pending. |
| L4 | AutoCAD 2027 orbit, Inventor 2027: pending (maintainer). |
| Cross review | v1: Codex, 2026-12-09, hold (two blockers, [review](cross-review-2026-12-09.md)). v2: pending. |

## Answers to the cross review (v2)

| Review point | v2 |
|---|---|
| P1 proxy destroyed while a restack uses it | all creation, use and destruction under the win_data mutex |
| P1 owned subsurface of an old owner surface | `owner_id` checked in `make_subsurface` (made again) and in `reconfigure_subsurface` (not touched); owned windows no longer `place_above` on their own reconfigure |
| P2 role-change lock inversion | `update_client_surfaces()` no longer called under the mutex (it deadlocked vanilla too) |
| P2 stale or inconsistent snapshot | dropped under the mutex (serial and surface id); inconsistent tree or missing popup list leaves the serial old |
| P2 popup-to-popup order on repaint | an owned window's reconfigure only positions; z-order changes restack the owner from `WindowPosChanged` |
| P2 global serial, recursion | iterative O(n) walk (4000-deep chain checked); the serial stays global (one restack per toplevel with client surfaces after any z-order change, see open points) |
| P3 parser and runner | non-sibling requests and compositor errors fail `wl-stack.py` (exit 3); a failing reproducer fails the runner; `present-churn-vk` added |
| P3 README wording | unused surfaces, id counter (below) |

## Rebuild and rerun

- Trial build: "Run workflow" of *Build Wine* on
  `test-run/winum-11.23-2-wayland-zorder-trial` (patches/series there has
  the candidate appended).
- L2/L3: a push to that branch, or "Run workflow" of
  *Compare the winewayland client subsurface z-order candidate*.
- Locally, against a built Wine tree:
  `bash scripts/test-wayland-zorder.sh <wine build dir> <outdir>` with
  `weston`, lavapipe, MinGW and the Vulkan headers installed
  (`VKINC` = directory with `vulkan/`, `EXPECT="A B B"`, `CHURN_CHECK=1`).

## Open points

- The stacking serial is global: after a z-order change anywhere in the
  process, each toplevel with client surfaces restacks once on its next
  update (two window-list requests, one parent lookup per descendant, a
  commit). How often AutoCAD dirties it during an orbit is not measured.
- A client surface that win32u moved to its unused list stays
  `data->client_surface` until it is replaced or detached and is
  restacked as such; older client surfaces of the same window that are
  not `data->client_surface` keep their place.
- Surface ids are a 32-bit counter; a wrap to an id still in use would
  need about 4 billion surfaces.
- The serial check and `present-churn-vk` cover the paths the review
  named; the AutoCAD layered popups (command line strip, dynamic input)
  are covered only by the L4.
