# winewayland: client subsurfaces in the Win32 z-order

Candidate, not in `patches/series`. Page:
[`docs/patches/winewayland-client-subsurface-zorder.md`](../../../docs/patches/winewayland-client-subsurface-zorder.md).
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

| B placed | Windows 10 | winewayland, vanilla 11.23-2 trial | with the candidate |
|---|---|---|---|
| created after A (below A in the z-order) | A | A | A |
| `raise`: `SetWindowPos(B, HWND_TOP)` | **B** | A | B |
| `nested`: B a child of A | **B** | A | B |

The candidate column so far comes from the automated L3 below
(protocol stream, headless Weston); on KDE it is the maintainer's L3.

AutoCAD 2027 presents its orbit into a new child window over the drawing
view, and under winewayland showed no intermediate frame (issue 6).

## What the patch does

- `wayland_surface_reconfigure_client()` only positions the subsurface;
  it no longer stacks it.
- `wayland_restack_client_surfaces(toplevel)` (window.c) takes one
  `NtUserBuildHwndList(0, toplevel, TRUE, ...)` snapshot of the window
  tree (siblings top first, each followed by its descendants), turns it
  into painter's order (siblings bottom first, each window before its own
  children; parents from `NtUserGetAncestor(GA_PARENT)`), then, under the
  win_data mutex, places every client subsurface of the toplevel above
  the previous one, the lowest above the toplevel's surface, and the
  subsurfaces of owned windows (popups, `owner_hwnd == toplevel`) above
  the topmost client subsurface, bottom first in the top-level z-order.
  It commits the toplevel surface, which applies the stacking.
- It runs only when a global stacking serial is newer than the one the
  toplevel was last stacked for. The serial is raised by
  `WAYLAND_WindowPosChanged` without `SWP_NOZORDER` or with show/hide,
  by creating or destroying a client subsurface, and by a new client
  surface for a window. On other presents the cost is one mutex lock and
  a compare. Callers: `wayland_client_surface_update()` (win32u calls it
  for each present and after each `WindowPosChanged`, under its
  `surfaces_lock`, without the win_data mutex) and `set_client_surface()`
  (after the mutex is released).
- An owned window's own reconfigure places it above the topmost client
  subsurface (remembered as `top_client_hwnd` of the owner's surface and
  checked again) instead of above the owner's own client surface.
- Each `wayland_surface` gets an `id` that is never reused; client
  subsurfaces and owned-window subsurfaces record the id of the surface
  they were created on. The restack only moves subsurfaces whose parent is
  the toplevel's current surface (`place_above` with a non-sibling is a
  protocol error), and a client subsurface left from an earlier surface of
  the same toplevel is recreated on the next attach.

## Validation

| Level | Status |
|---|---|
| L0 | 2026-12-09, passed: trial series + candidate, both architectures, `--fuzz=0`, [run 48206291192](https://github.com/Harvi654/winum/actions/runs/48206291192) (`test-run/winum-11.23-2-wayland-zorder-trial`); `winum-11.23-2-x86_64.tar.xz` SHA-256 `0a444f7949bc6f9eb4cea8355e8401a5a7e5e469230e7ed5673b5ecd51c6183b`. The patch applies with `--fuzz=0` to vanilla 11.23 and to the trial series; winewayland.drv compiled locally (x86_64, no warnings). |
| L1 | none: no Windows counterpart for the Wayland driver; Windows behaviour from `present-stack-vk auto` (see the table). |
| L2 | [run 48208057422](https://github.com/Harvi654/winum/actions/runs/48208057422), pending: user32 and win32u under Xvfb, paired (trial series without / with the candidate). These run the X11 driver, which the patch does not touch; they show that win32u and user32 are unchanged. The same run repeats `user32:win`, `user32:msg` and `win32u:win32u` under winewayland (headless Weston), paired. |
| L3 | Local, 2026-12-09 (Wine 11.23 + trial series, x86_64, Weston 13 headless, llvmpipe): `wl-stack.py` on the `WAYLAND_DEBUG` stream of `present-stack-vk auto`, `auto raise`, `auto nested` gives A, A, A without and A, B, B with the candidate; no protocol error; 8-10 `place_above` per run instead of 37-39. CI repeats it in run 48208057422. Maintainer on KDE: pending. |
| L4 | AutoCAD 2027 orbit, Inventor 2027: pending (maintainer). |
| Cross review | pending (Codex). |

## Rebuild and rerun

- Trial build: "Run workflow" of *Build Wine* on
  `test-run/winum-11.23-2-wayland-zorder-trial` (patches/series there has
  the candidate appended).
- L2/L3: a push to that branch, or "Run workflow" of
  *Compare the winewayland client subsurface z-order candidate*.
- Locally, against a built Wine tree:
  `bash scripts/test-wayland-zorder.sh <wine build dir> <outdir>` with
  `weston`, lavapipe, MinGW and the Vulkan headers installed
  (`VKINC` = directory with `vulkan/`, `EXPECT="A B B"`).

## Open points

- Owned windows are ordered among themselves only by the restack, which
  runs on the owner's next client update; an owned window's own
  reconfigure puts it right above the client subsurfaces, below other
  owned windows (as before the patch).
- Client surfaces that win32u keeps unused (`use_window_client_surface(FALSE)`)
  keep their subsurface and are not restacked; whether this is AutoCAD's
  issue 2 (old drawing over the new one) is not checked.
- Issue 1 (`wl_subsurface ... no parent`) is not addressed: the owned-window
  path still calls `place_above` from its own reconfigure as before; the
  new restack skips orphaned subsurfaces.
