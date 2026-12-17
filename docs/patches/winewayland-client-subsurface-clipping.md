# Clip local OpenGL client subsurfaces

<!-- winum-test: l3-only: Wayland viewport and subsurface operations have no Windows API counterpart. The client-clip probe measures Windows desktop output. -->

The oversized red sibling in the KDE visible-child experiment extended
outside the frame. The [isolated probe](../wine-repro/winewayland-client-subsurface-clipping/README.md)
shows an intermediate ancestor boundary missing even on the collection
without the remote order candidate. Wine maps a client rectangle to the
root. wayland_surface_reconfigure_client sets the viewport destination
without cropping the source at intermediate client edges.

V1 intersects rectangular ancestor clients before taking win_data_mutex.
It uses the EGL attached size for a matching one-to-one crop, moves the
destination and commits viewport changes even without another swap.
A disjoint child loses its subsurface role. On return the old image is
discarded before remapping, as measured in the Windows quiet restore.

| Check | Status |
| --- | --- |
| Windows 10 reference | 50115057738, x86_64 and i686 identical, both exit 0 |
| Weston before | 50115484832, seven phases differ on each architecture |
| L0, paired L2, L3 | Pending candidate CI |
| Review and L4 | Pending |

This first experiment targets a fixed-size local GL buffer. It leaves
Vulkan and mismatched monitor/client dimensions outside the crop.
Check first-frame exposure before EGL reports the size, drawable reuse,
concurrent resize, hidden swaps, RTL and fractional scale separately.
A viewport outside an attached buffer is a protocol error. Test rapid
buffer changes before any promotion. No attribution of the AutoCAD
strip or input pauses follows from the local test.

For a Wine report, describe the oversized nested GL child and compare
the four edge samples with Windows. Keep the upstream report separate
from the local experiment.
