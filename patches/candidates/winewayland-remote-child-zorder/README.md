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
Maintainer cross-review and offline Windows measurements are pending.
