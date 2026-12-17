# Handoff: winewayland - stack client (Vulkan) subsurfaces in the Win32 z-order

**Completed for local clients.** [V3 validation](https://github.com/Harvi654/winum/blob/topic/winewayland-client-subsurface-zorder/docs/patches/winewayland-client-subsurface-zorder.md) includes review,
CI and KDE L3/L4. The 11.23-2 collection includes this change at `68d1f20`
and the cursor fix at `144ea4e`. [CAD evidence](README.md) records issues
outside that scope. [Remote child order](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md) remains a separate trial.

## Original Wine 11.23 problem

AutoCAD 2027 (DirectX 12 through vkd3d-proton) under Wine's Wayland
driver: an orbit (Shift + middle button drag) shows no intermediate
frames; the view jumps to the final position after the release.
The earlier Inventor jumps did not reproduce on the matched baseline.

Measured (README, "Cause of issue 6 found"): during the orbit AutoCAD
shows a new child window over the drawing view, of the same size, and
presents the orbit into a new swap chain on it. winewayland creates a
client surface for it, a `wl_subsurface` of the top-level window's
surface, and `wayland_surface_reconfigure_client()`
(`dlls/winewayland.drv/wayland_surface.c`) calls

    wl_subsurface_place_above(client->wl_subsurface, surface->wl_surface);

on every reconfigure of every client surface. `place_above(parent)`
puts a subsurface directly above its parent, below all its siblings, so
the stacking of client subsurfaces follows the order of their last
reconfigures, not the Win32 z-order. The orbit's frames reach the
compositor (40 dmabuf attaches during one orbit) but sit under the
drawing view's subsurface, which keeps showing the last frame.

Owned popups have the same rule in
`wayland_surface_reconfigure_subsurface()`: placed above the owner's
(single) client subsurface or the owner's surface.

Upstream Wine master (`00bebd7f54`, 2026-12-08) still has the same code.
winum's Wine version is 11.23 (`wine/version.env`).

## Reproducer (the test)

`present-stack-vk.c` in this directory, built by
`.github/workflows/build-measure-bundle.yml` with
`list=docs/wine-repro/winewayland-cad/measure.list`
(run 48199186912 built it). Child A (red, presented once) and, on Space
or a click, child B with the same rectangle and its own swap chain,
presenting green and blue every 50 ms; again removes B.

Usage `present-stack-vk.exe [auto|manual] [raise|nested]` (built by run
48201092660, exe SHA-256 `33a689b0...28864a9f`). Measured 2026-12-09:

| Placement | Windows 10 (dual boot, `auto`) | winewayland, winum 11.23-2 trial |
|---|---|---|
| (none): B a sibling created after A | A visible (B is below A in the z-order) | A visible |
| `raise`: B sibling, `SetWindowPos(HWND_TOP)` | **B visible** | A visible - wrong |
| `nested`: B a child of A | **B visible** | A visible - wrong |

The maintainer used Windows 10 dual boot for the Vulkan reference.
On KDE Plasma 6, v3 (48250110677) matched Windows A/B/B and the layered
drag continued updating. AutoCAD orbit, zoom and drawing switches worked.
The Inventor control showed no regression. The driver change is l3-only.

## Scope of the result

V3 uses Win32 painter order and validates surface generations. The
plain sibling control keeps A above B. Neither child attachment across
processes nor clipping to an ancestor follows from these three checks.
For subsequent work preserve all three placements, popup recreation,
churn and `present-drag-vk child layered`. Keep the `foreign` control
separate because its swapchain belongs to another process.
