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
