# Rendering and composition

[Guide](README.md) · [Window relationships](windows.md) · [Wayland cases](wayland.md)

Ask three separate questions. What content did the app produce? Which
window and region should show it? What reached the display after composition?
One application can use several paths in the same frame.

| Path to identify | Useful observation | What it leaves open |
| --- | --- | --- |
| GDI or a software window surface | Invalid region, paint cycle, surface damage and shared-memory buffer commits | Whether a GPU child covers the result |
| WGL / OpenGL | Context, target HWND, swaps, surface lifetime | Whether the compositor displays that surface in front |
| Direct3D through WineD3D, DXVK or vkd3d-proton | Actual loaded implementation, selected adapter, device and swap chain | Which API a particular popup or embedded view uses |
| Vulkan presentation | Surface, swap chain, image extent, destination, crop and present result | Whether a parent applied pending subsurface state |
| Layered, composed or cross-process content | Producer PID, HWND owner PID, alpha, handoff, first and last frame | Whether the previous surface survived hide, resize or teardown |

DXVK commonly maps D3D11 to Vulkan and vkd3d-proton maps D3D12 to Vulkan.
Native Vulkan can reach the same driver without either translator.
A loaded DLL alone cannot identify the active drawing path. Record each
view separately, especially when a web view shares a frame with a CAD canvas.

## Public contracts and implementation boundaries

- [GDI clipping](https://learn.microsoft.com/en-us/windows/win32/gdi/clipping)
  and [the update region](https://learn.microsoft.com/en-us/windows/win32/gdi/the-update-region)
  help separate where drawing is allowed from what needs repainting.
- [DWM](https://learn.microsoft.com/en-us/windows/win32/dwm/dwm-overview),
  [DirectComposition](https://learn.microsoft.com/en-us/windows/win32/directcomp/directcomposition-portal)
  and the [DXGI flip model](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-flip-model)
  describe different layers of Windows presentation. A visual tree can
  contain more elements than the HWND tree.
- On Wayland inspect [wl_subsurface](https://wayland.freedesktop.org/docs/html/apa.html#protocol-spec-wl_subsurface)
  for position, stacking and synchronized content. Position and stacking
  changes require the parent commit even when content is desynchronized.
  If the parent is itself effectively synchronized, follow pending state
  up to the ancestor whose commit applies it. A desynchronized child
  can still inherit synchronization. Wine 11.23 requests desync for both
  paths in wayland_surface.c. Trace the actual surface tree.
  Check the [xdg-shell protocol](https://wayland.app/protocols/xdg-shell)
  separately for configure, window geometry and popup roles.

## When the compositor controls the next frame

- With xdg-shell, honor the specified maximized window geometry or risk
  invalid_surface_state. Tiled edge flags describe adjacent edges. Record
  the configure serial, size, state, acknowledgement and committed window
  geometry. A state transition can leave dimensions unchanged.
- A [frame callback](https://wayland.freedesktop.org/docs/html/apa.html#protocol-spec-wl_surface)
  schedules drawing. The compositor should avoid sending it for a fully
  invisible surface. Check reveal and resume separately. A callback alone
  cannot establish that the pixels were displayed.
- With [fractional scale](https://wayland.app/protocols/fractional-scale-v1)
  and [viewporter](https://wayland.app/protocols/viewporter), record the
  preferred scale in 120ths, integer buffer extent, source crop and logical
  destination. Check rounding at odd sizes and monitor boundaries.
- Where [explicit sync](https://wayland.app/protocols/linux-drm-syncobj-v1)
  is negotiated, track acquire and release timeline points per buffer.
  Distinguish readiness for compositor access from safe reuse by the
  producer. Record which protocol was actually used.

## Worked case from winum-11.23-2

In the [orbit investigation](../patches/winewayland-client-subsurface-zorder.md)
40 buffers reached the compositor during one orbit while the displayed
drawing appeared frozen. In vanilla Wine 11.23, inspect
`dlls/win32u/window.c` (client_surface_present and client_surface_update)
and `dlls/winewayland.drv/wayland_surface.c`
(wayland_surface_reconfigure_client). Repeated placement immediately above
the parent could put a client below its siblings.

The [stack probe](../wine-repro/winewayland-cad/README.md) showed A/A/A
on vanilla and A/B/B on Windows 10 and v3. A separate churn probe exposed
lock ordering and stale parent lifetime problems. Keep both tests when
changing clipping. Correct ordering of two visible children says nothing
about a child whose parent was recreated.

## Suspension and fractional placement

Where xdg-shell supports the suspended state, distinguish a compositor
request to save work from unmapped or destroyed content. Log negotiated
versions, state removal and redraw on resume. The vanilla driver search
found no named suspended handler. Fractional-scale leaves subsurface
position and size rounding unspecified. Record logical and physical
bounds and predeclare acceptable edge rounding per compositor. Check
interior markers independently so tolerance cannot hide a missing child.
