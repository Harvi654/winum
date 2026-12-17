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
| L0 | [50122134381](https://github.com/Harvi654/winum/actions/runs/50122134381), f0475d2 on 144ea4e, package built and verified. |
| L2 X11 | 58 paired units, no changes. |
| L2 KWin | No regressions in the two required win32u pairs. Baseline-only known flaky failures at win32u.c 792 and 848 on x86_64. Four advisory user32 win/msg units did not finish on either side. |
| L3 KWin | A/B/B, 3441 churn presents with no acquire or present errors, 12/12 popup rounds in order. |
| L3 Weston | All eight settled samples per architecture matched Windows, including all 88 RGB points, hit targets and swap counts per architecture. |
| Physical KDE | x86_64, f0475d2. All eight hit strings and swap counts matched, exit 0. Visual check passed. GetPixel unavailable. All four driver diagnostics concerned the optional clipboard protocol. [Details](../wine-repro/winewayland-client-subsurface-clipping/README.md#physical-kde-result) |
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
