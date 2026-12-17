# Remote GL child order on native Wayland

Base: topic/winum-11.23-2 at 144ea4e5aedb584794ced4f9b818ab5baf76158a.
The candidate series records v3 followed by the new patch. The release base
already contains the first entry. The CI checkout inserts only the second
immediately after v3, keeping the cursor patch and all other release entries.

The Wayland driver keeps a non-owning list of active foreign HWND drawables
on local roots. New drawables become active on present. Replacement,
detachment and caching remove the prior entry under win_data_mutex. v3
validates the live parent's generation before placing the corresponding
Wayland subsurface or using it as a sibling. Local drawables keep their
existing path.

A permanently parented EGL surface sits inside a transparent one-pixel
Wayland surface. The core subsurface protocol allows a child to extend
beyond its parent. Mapping/unmapping the parent changes visibility without
requiring another EGL buffer. The one-pixel buffer contains no frame data.
A genuine resize/reparent invalidates the remote chain. Window ordering and
visibility updates can reuse it; the existing asynchronous invalidation message
asks the root owner to update its clients. The driver queries Win32 visibility
and snapshots painter order outside win_data_mutex. A hidden PRESENT with a
live chain releases its slot without entering EGL swap. A message for a chain
already destroyed has no live slot to release.

See the [measurement](../../../docs/wine-repro/winewayland-remote-child-zorder/README.md)
and [validation page](../../../docs/patches/winewayland-remote-child-zorder.md).
L0 and paired L2 completed in [run 48698137703](https://github.com/Harvi654/winum/actions/runs/48698137703).
Paired Weston Vulkan controls matched. The default-format GL probe
hit an incomplete framebuffer there. Explicit RGBA8 removed the error,
but Weston stopped after one sample without an external chain. On physical
KDE both RGBA8 runs completed eight samples with no GL errors. Desktop
readback was unavailable. The local red sibling crossed the window frame.
The [review](cross-review-claude-2026-12-16.md) and offline Windows reference
are in. Physical KDE reached seven hidden discards on each architecture.
AutoCAD switched between Home and drawings, but the lower strip stayed
stale and cancelling a selection stalled the application. Keep the
candidate on hold. The validation page records the unresolved checks.
