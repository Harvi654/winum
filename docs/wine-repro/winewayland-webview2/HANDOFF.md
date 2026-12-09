# Handoff, 2026-12-09

| Source | Revision |
| --- | --- |
| Research branch base, winum main | `1fb90eda726c6d2e7050b7179dff6b90550323fd` |
| CAD measurements and handoff, topic/winewayland-cad | `2254d7bc6d913b5ab842b0d16b2c67f86b8c6339` |
| Z-order topic v3 | `ddce8ad820d65f62b419d01d4b9f8bd609ac3211` |
| Candidate trial | `6e474cb6f6ea2ab70127b8c6953b029967519bf8` |
| Matched baseline, trial parent before candidate series entry | `07e6450c9fef05b81bbb79f2da3d9dc62d820ebb` |
| Upstream Wine 11.23 tag target | `6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987` |
| Upstream Wine HEAD inspected | `00bebd7f5468ef818b37493e61806140d99278fe` |
| Inventor historical source checkout | `efefac188c6a5faf4a76ba53398460174c4847e3` |
| DBCT record and method | `3a5cec12e0918af7de92ec650307dc9bc13ba558` |

Remote branch heads were checked. The other recent Claude branch inspected at `ee6165c61708a2362bce298329c184f94221fc07` concerns Windows UI measurements. The candidate patch SHA-256 agrees between topic and trial (`dc35aa6f5f142777d3e0a7fef64148ee2fc7d0de1d2b2dfced9469ec82055466`). The trial series differs by one extra patch entry. At the December 9 check, [build 48250110677](https://github.com/Harvi654/winum/actions/runs/48250110677) and [validation 48250112208](https://github.com/Harvi654/winum/actions/runs/48250112208) were in progress. V2 physical Vulkan stacking and v3 protocol replay are recorded. V3 physical KDE capture remains open. Earlier Weston paired units were incomplete after compositor assertions. Use that pair for causal comparison and main as an optional release control. DBCT is accessible by its exact revision, although the documented path is absent at the current baseline trial tip. [DBCT record](https://github.com/Harvi654/winum/blob/3a5cec12e0918af7de92ec650307dc9bc13ba558/docs/wine-repro/d3dcompiler-blob-part-root-signature/dbct.md) · [DBCT method](https://github.com/Harvi654/winum/blob/3a5cec12e0918af7de92ec650307dc9bc13ba558/docs/dbct.md)

**Next measurement:** run the existing `child-paint.c` and screenshot checker on the paired builds at the same Plasma 6 scale. Return driver verification, both paint counts, exit status, and green/blue pixel counts before and after the same pointer action. A build or compositor start failure is incomplete. This checkout produced source analysis only. No current visible GDI, WebView2 or CAD run was executed here.

**Maintainer:** provide the paired visible captures or their numeric summaries, the offline Windows GDI reference, and a decision on whether the WebView2 runtime can be provisioned in the offline reference VM. The Vulkan dual-boot exception from December 8 is limited to Vulkan child-window tests.

**Z-order coordination:** use the exact v3 patch for the comparison and obtain physical KDE results when available. Ask the z-order author for updated candidate and test evidence if the branch advances. Defer popup placement, fractional DPI repair, general DirectComposition and GPU sharing until isolated behavior requires them.
