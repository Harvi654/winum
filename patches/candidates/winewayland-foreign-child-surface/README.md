# Foreign Vulkan child frame experiment

**Shelved on 2026-12-10.** V1 displayed a green foreign Vulkan child on
KDE native Wayland. This establishes that the root owner can display a
completed frame from the producer. Keep this branch as the record of
that experiment. The idle-removal change in v2 (`430321f`) has no
on-screen verification. The planned v2 retest has been withdrawn.

The first forced GL run queued 174 presents and released 173 images
while the page stayed white. [Trial 48585142143](https://github.com/Harvi654/winum/blob/topic/winewayland-cad/docs/wine-repro/winewayland-cad/README.md) later displayed
the full Start page using Wine 11.23's remote GL swapchain. Wine already
manages image handles, presentation and release in the owner. Further
work follows that upstream path. Default Vulkan delivery and Inventor
GDI remain separate. [Current status](https://github.com/Harvi654/winum/blob/topic/winewayland-webview2-research/docs/wine-repro/winewayland-webview2/README.md)

### Original experiment and validation procedure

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
runs. No CAD run is planned for this experiment. Inventor's
measured GDI blits need a separate candidate.

The package built and both X11 L2 result files matched across 56 units.
On native Wayland the maintainer saw green B in v1. Its disappearance after removal depended on pointer motion in the observed run. Idle removal on v2 and independent review remain unverified. [Validation record](../../../docs/patches/winewayland-foreign-child-surface.md)
