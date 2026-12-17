# Wayland build map

Use the [status overview](README.md) to choose the comparison. A trial
includes only the changes on its recorded base.

| Build or source | Purpose and result |
| --- | --- |
| `07e6450` vs `6e474cb`, run 48250110677 | Matched local z-order test. Physical KDE v3 passed stack and layered controls. [Validation](https://github.com/Harvi654/winum/blob/topic/winewayland-client-subsurface-zorder/docs/patches/winewayland-client-subsurface-zorder.md) |
| `68d1f20` → `144ea4e5aedb584794ced4f9b818ab5baf76158a` | Local z-order v3 followed by [cursor v4](https://github.com/Harvi654/winum/blob/144ea4e5aedb584794ced4f9b818ab5baf76158a/docs/patches/win32u-cursor-foreign-process.md) in the 11.23-2 collection. Use the latter as the reference for remote ordering. |
| [48585142143](https://github.com/Harvi654/winum/blob/topic/win32u-remote-swapchain-dmabuf/docs/wine-repro/win32u-remote-gl/README.md) | First GL diagnostics with z-order v3, without the cursor or d3dcompiler fixes. Start rendered, then stayed above the drawing. |
| [48676761292](https://github.com/Harvi654/winum/blob/topic/win32u-remote-gl-owner-trace/docs/wine-repro/remote-gl-owner/README.md) on `144ea4e` | Owner trace. The Home HWND was in 34 applied lists and had no local lookup match in any of them. |
| 48698137703, `e01445d` on `144ea4e` | Remote ordering trial. Drawing and Start transitions work. [KDE observations](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md) and [both overrides off](https://github.com/Harvi654/winum/commit/8553e495c071b011921a7cfc6743b27cffd6b35b) leave clipping and latency open. |
| 48734295768, 50106415672 | Eight-phase Windows reference and separate explicit RGBA8 probe respectively. [Physical RGBA8 and headless results](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md#paired-rgba8-results) |

## Original investigation revisions, 2026-12-09

| Source | Revision |
| --- | --- |
| Research branch base, winum main | `1fb90eda726c6d2e7050b7179dff6b90550323fd` |
| CAD measurements and handoff, topic/winewayland-cad | `2254d7bc6d913b5ab842b0d16b2c67f86b8c6339` |
| Z-order topic v3 | `ddce8ad820d65f62b419d01d4b9f8bd609ac3211` |
| Local z-order trial | `6e474cb6f6ea2ab70127b8c6953b029967519bf8` |
| Matched baseline, trial parent before candidate series entry | `07e6450c9fef05b81bbb79f2da3d9dc62d820ebb` |
| Upstream Wine 11.23 tag target | `6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987` |
| Upstream Wine HEAD inspected | `00bebd7f5468ef818b37493e61806140d99278fe` |
| Inventor historical source checkout | `efefac188c6a5faf4a76ba53398460174c4847e3` |
| DBCT record and method | `3a5cec12e0918af7de92ec650307dc9bc13ba558` |

The original z-order trial added one series entry to the baseline.
The patch SHA-256 was `dc35aa6f5f142777d3e0a7fef64148ee2fc7d0de1d2b2dfced9469ec82055466`.
[DBCT record](https://github.com/Harvi654/winum/blob/3a5cec12e0918af7de92ec650307dc9bc13ba558/docs/wine-repro/d3dcompiler-blob-part-root-signature/dbct.md) · [DBCT method](https://github.com/Harvi654/winum/blob/3a5cec12e0918af7de92ec650307dc9bc13ba558/docs/dbct.md)
