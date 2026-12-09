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
is taken. Subsurfaces left over from an earlier surface of the toplevel
are never moved (that is a protocol error) and client subsurfaces are
recreated for the new surface.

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
| L0 | trial series (winum-11.23-2 trial) + candidate, both architectures, `--fuzz=0`: [run 48206291192](https://github.com/Harvi654/winum/actions/runs/48206291192), passed; binary SHA-256 `0a444f79...ecd51c6183b` | 2026-12-09 |
| L1 | none (`l3-only`, reason above) | - |
| L2 | [run 48208057422](https://github.com/Harvi654/winum/actions/runs/48208057422), pending: user32 and win32u paired under Xvfb (X11 driver - the patch is not exercised there, the run shows the rest of the series is unchanged) and `user32:win`, `user32:msg`, `win32u:win32u` paired under winewayland (headless Weston) | 2026-12-09 |
| L3 | local: vanilla A, A, A; candidate A, B, B (Windows: A, B, B); no protocol error; 8-10 `place_above` per run instead of 37-39. CI repeat in run 48208057422. KDE (maintainer): pending | 2026-12-09 |
| L4 | AutoCAD 2027 (DirectX 12, vkd3d-proton) orbit, zoom, command line, dynamic input, second drawing; Inventor 2027 on its Wayland copy, DirectX 11 and 12: pending | - |
| Cross review | pending (Codex) | - |

## Open points

- Owned windows are ordered among themselves when the owner's client
  surfaces are next updated; an owned window's own reconfigure puts it
  right above the client subsurfaces, below other owned windows, as
  before the patch.
- Client surfaces that win32u keeps unused keep their subsurface and
  are not restacked (possibly AutoCAD's issue 2, not checked).
- Issue 1 (`wl_subsurface ... no parent`) is not addressed; the restack
  itself skips orphaned subsurfaces.
- The stacking serial is global: a z-order change anywhere in the process
  makes every toplevel with client surfaces restack once on its next
  present (one server call for the window list).

## Notes for a Wine bug report

Under the Wayland driver, a window with a Vulkan swap chain whose child
window (or a sibling raised with `SetWindowPos(HWND_TOP)`) also presents
with Vulkan: Windows shows the child (or the raised sibling) on top; Wine
shows the window that presented last at the bottom, so the child stays
hidden. Steps: `present-stack-vk.exe manual raise` / `manual nested`
(public source in this repository), press Space: Windows shows green and
blue over red, Wine keeps red. Cause in words: the driver places each
client subsurface directly above the toplevel surface on every present.

## History

- v1 (2026-12-09): first version.
