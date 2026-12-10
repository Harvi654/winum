# Architecture options

Make the presenting process responsible for its Wayland objects. If the
current GDI control reproduces and the owner never gets valid pixels, retain
the existing Wine window-surface lifecycle and investigate how a foreign DC
can draw into an owner-presentable destination. If valid pixels already
reach the owner, focus on the observed clip, damage, commit or ordering fault.

| Approach | Fidelity and clipping | Performance, lifetime and locking | Compatibility and testability |
| --- | --- | --- | --- |
| Reuse owner surface and existing update path | Reuses existing clip and presentation machinery once a valid destination is identified. | Can preserve buffer pooling and dirty tracking. Needs generation checks on recreate and a lock audit at the foreign-to-owner boundary. | Natural fit with v3 and driver-scoped fallback. Test synthetic first, then paired X11. |
| Batch ownership transfers of software pixels | Suitable for measured opaque final pixels. A private target lacks the existing destination needed by blending and destination-dependent ROPs. | Fewer handoffs than per-tile sync. Coalescing needs ordering, bounded backpressure, clipping snapshots, and destruction cancellation. Synchronous owner waits risk reentrancy or deadlock. | Good diagnostic option. Broader GDI behavior requires explicit differential checks before any promotion. |
| Shared backing and dirty-region signaling | Candidate for operations that require current destination pixels. Server/DC clipping still needs correct coordinates and ownership. | Potentially less copying. Writer synchronization, ordering of dirty notification, handle lifetime, process exit and compositor buffer release must be accounted for. Measure contention, copy bytes and repaint latency. | Keep X11 path as control. Requires independent tests of overlapping writes, mixed bitness, stale generations and resize. |
| Specific GPU sharing or composition support | Appropriate if a documented host/API test proves this first failing boundary. | Synchronization and ownership span devices and processes. Measure handle open, fences or keyed synchronization where applicable, device loss and release. | Gate on standalone GPU/visual-host evidence. Preserve software controls and v3 client-surface behavior. |

The old draft created a private surface for the foreign DC, copied opaque
tiles via synchronous marshalled messages, copied into the owner surface and
flushed per transfer. It proved that restored pixels could reveal Inventor
Home under one configuration. It lacked a reliable destination view for
transparent drawing and ROPs, clipping updates and generation-aware lifetime.
It also opened a reentrant wait path. Copies, synchronous round trips and
frequent presentation are plausible contributors to the reported slowdown.
There is no profiling breakdown. Reuse the experiment's separation of
producer and presenter as a diagnostic model. Leave bridge code archived.

A later patch should address the first confirmed failure and minimize common
API changes. Generic compositor or DWM work has no demonstrated dependency
in this investigation. Review any owner/presenter design with the z-order
author before tests that mix software painting and client subsurfaces.

## GPU delivery for a foreign child HWND

The baseline attachment trace identifies the first GPU divergence.
The helper updates its client surface 22 times and never reconfigures
it because the top-level surface is owned by A. The helper's surface
therefore remains roleless. A renderer-side reorder cannot address
that boundary. [Measured attachment comparison](TEST-PLAN.md#b1-gpu-child-ownership-control)

A core Wayland object ID is connection-local. The subcompositor takes
two surfaces known to the same connection. XDG foreign can establish a
transient toplevel relationship across connections. It supplies neither
a cross-client subsurface nor Win32 child clipping and stacking.
[Wayland subcompositor protocol](https://wayland.freedesktop.org/docs/html/apa.html#protocol-spec-wl_subcompositor) ·
[XDG foreign protocol](https://wayland.app/protocols/xdg-foreign-unstable-v2)

| Option | Protocol and performance | Synchronization and v3 integration |
| --- | --- | --- |
| Owner-side subsurface with imported DMA-BUF | A owns both Wayland surfaces and imports B's image via the Linux DMA-BUF protocol. Transfer FDs via Wine's Unix FD-passing machinery or an authenticated IPC path, plus image layout, format, planes and modifier metadata. Zero-copy is conditional on export and import support, device compatibility and compositor acceptance. Ordinary Vulkan WSI images cannot be assumed exportable. Check whether a controlled offscreen exportable image or a GPU copy into an exportable buffer is required. | Match producer completion and compositor release before reuse. Negotiate supported explicit sync or establish a correct implicit-sync path. Handle stale generations, hide, resize and producer exit. Associate the owner-side proxy with B's HWND so v3 can order it with other children and popups. Use the existing toplevel surface identity and generation rules. Keep fence waits and IPC outside the driver window-data lock. |
| B owns a separate Wayland connection and surface | Core Wayland cannot place this surface as a subsurface of A. Separate toplevels can approximate window placement on some compositors at the cost of clipping, input and ordering fidelity. A single shared or brokered Wayland connection would need to mediate object lifetimes, IDs, event dispatch and WSI access. | V3 cannot order objects across connections. A broker that owns both surfaces could use v3, but adds architectural scope even before frame synchronization. |
| Offscreen render and copy in A | B renders offscreen. A consumes finished frames and copies or composites them into its backing or an owner-side child subsurface. A CPU readback and upload is a practical diagnostic, with bandwidth, stalls and latency costs. A GPU copy still requires a shareable resource or explicit transfer path. Neutron's Adobe bridge is a precedent for delivering completed pixels to the owner. X11 is the visible reference through its different windowing path. | Batch and bound queued frames. Track producer completion, damage, release, clipping and generation changes. Copying into A's base surface risks covering the child with A's GPU content, as observed in Neutron's Ableton case. A separate owner-side surface allows v3 to stack B but still needs correct clipping and lifetime. |

Evaluate the owner-side subsurface first. A supplies the role, geometry
and v3 stacking keyed by the foreign HWND. B transfers a completed image.
Establish one exported image, one visible owner-side attach and one release
acknowledgment on the same GPU and compositor before designing swapchain
semantics or a multi-frame queue. Bind the transfer to A's surface generation
and tear it down when either process or the HWND disappears. A one-frame
copy can establish correctness when export is unavailable. Leave the GDI
surface lifetime and raster-operation question separate until the GPU
boundary and the app's active presenter are known.
[Linux DMA-BUF protocol](https://wayland.app/protocols/linux-dmabuf-v1) ·
[Explicit synchronization protocol](https://wayland.app/protocols/linux-drm-syncobj-v1) ·
[Neutron Adobe bridge](https://github.com/Nico-LaFoucate/neutron-wine/commit/7a59773)
