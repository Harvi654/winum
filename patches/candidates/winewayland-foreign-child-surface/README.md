# Foreign Vulkan child frame experiment

Base: winum main `1fb90ed` plus client subsurface z-order v3
`ddce8ad`, Wine 11.23. Use `WINEWAYLAND_FOREIGN_CHILD=1` for both
processes on native Wayland. The default does not enable capture.

The diagnostic copies one 8-bit RGBA/BGRA frame per compatible
swapchain into an opaque SHM buffer on the owning connection. Up to
three attempts accommodate early window setup. The original host
present still runs. This v1 covers one foreign child per root,
entirely contained geometry, a single-swapchain present without
extensions, and a graphics queue with host-coherent staging. The root
timer removes the proxy after a producer exit, child destruction,
visibility or geometry change. A new compatible swapchain can provide
a resized frame. Test timer dispatch and destruction on the target
compositor. This is a static frame proof; animated page content and
throughput require repeated frame delivery.

The Vulkan work and message timeout happen after client surface update
returns. No external process, GPU or compositor wait is made with
the Wayland window-data mutex held. Owner geometry and producer
liveness are checked outside that mutex. The proxy uses the root
surface's lifetime and follows v3 stacking by child HWND.

Use the CAD topic's `present-stack-vk` (foreign helper from `61d1fab` or
later). Test `manual foreign` and `auto foreign` with and without the
opt-in, then check `auto nested`, `auto raise`, `auto`, and
`present-drag-vk child layered`. Record visible B color, whether B
disappears on close or helper termination, and resize/recreate. Use
`WINEDEBUG=+pid,trace+fps,trace+waylanddrv` to count accepted frames
and receive latency. One delivered frame does not give a sustainable
frame rate. For Windows evidence use the recorded foreign and nested
runs. AutoCAD is a follow-up check after the visible proof. Inventor's
measured GDI blits need a separate candidate.

The package built and both X11 L2 result files matched across 56 units.
On native Wayland the maintainer saw green B in v1. Its disappearance after removal depended on pointer motion in the observed run. V2 needs one manual foreign idle-removal test. Claude review is pending. [Validation record](../../../docs/patches/winewayland-foreign-child-surface.md)
