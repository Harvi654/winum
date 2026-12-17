# Embedded WebView2 under native Wayland

## Current status by build

The reference collection for this investigation is `topic/winum-11.23-2` at
`144ea4e`. It includes local subsurface ordering and foreign cursor lookup.
The remote child ordering experiment is separate and remains on hold.
See the [build map](HANDOFF.md) and [CAD observations](https://github.com/Harvi654/winum/blob/topic/winewayland-cad/docs/wine-repro/winewayland-cad/README.md).

| Path | Evidence | What remains |
| --- | --- | --- |
| [Local Vulkan stacking](https://github.com/Harvi654/winum/blob/topic/winewayland-client-subsurface-zorder/docs/patches/winewayland-client-subsurface-zorder.md) | KDE v3 matches Windows in plain, raise and nested (A/B/B). AutoCAD orbit, zoom and drawing switches work. | Stacking determines which client is above another. It does not bound the pixels of a child to its ancestors. |
| [Cursor lookup](https://github.com/Harvi654/winum/blob/144ea4e5aedb584794ced4f9b818ab5baf76158a/docs/patches/win32u-cursor-foreign-process.md) | Windows resolves a live foreign cursor. Wine baseline returns 1402. V4 passed paired CI and restored cursor visibility over Start and Home. | Track What's New cursor shape and hover highlighting separately from image delivery. |
| [Default AutoCAD path](RESEARCH.md#application-presentation-trace-2026-12-10) | WebView2 updates a foreign Vulkan client. Synthetic foreign B has no subsurface on baseline or v3. | The [one-frame copy](https://github.com/Harvi654/winum/blob/topic/winewayland-foreign-child-surface/patches/candidates/winewayland-foreign-child-surface/README.md) proved visibility only. V2 was shelved without testing. Default Vulkan transport remains open. |
| [Forced OpenGL](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md) | ANGLE GL plus WebView2 `EmulateModeset=y` carried the full Start page on Wine 11.23. With owner ordering (`e01445d`), Open brings a drawing forward and Start works again with a drawing open. | A stale bottom strip and reproducible pauses block promotion. Turning both overrides off restores normal drawing behavior but leaves Start blank. |
| [Inventor Home, node Q](DEPENDENCY-TREE.md) | 153 GDI blits to a window DC without a backing surface. Native `child-paint` gives zero blue pixels on both compared builds. | Investigate the GDI destination separately. The GL result applies to AutoCAD. |

## Next discriminating checks

1. **Clipping.** A red local GL sibling crossed the window frame on KDE.
   Compare a marked oversized child against a smaller intermediate parent,
   including movement and resize without another swap. Check compositor
   pixels on both sides of the edge. The AutoCAD strip still needs its own
   comparison.
2. **Stalls.** Align Esc with the owner thread and queued frames. The longest
   acquire ended on destruction. The trace has no Esc timestamp.
   [Physical results and timings](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md#physical-rgba8-and-acquire-completion)

See the [test plan](TEST-PLAN.md), [dependency tree](DEPENDENCY-TREE.md),
[source research](RESEARCH.md) and [architecture decisions](ARCHITECTURE-OPTIONS.md).
The [historical GDI measurements](TEST-PLAN.md#stage-a-measurements-2026-12-09)
use a different producer from the OpenGL tests.

## Reproducer provenance

`child-paint.c` and `check-screenshot.py` are unchanged copies from
[Autodesk-Inventor-for-Linux at efefac188c6a5faf4a76ba53398460174c4847e3](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/tree/efefac188c6a5faf4a76ba53398460174c4847e3/docs/wine-repro/winewayland-cross-process-gdi).
The C source retains its original LGPL-2.1-or-later notice. The
`measure.list` builds both PE architectures with the existing bundle
workflow. Run the executables individually for this interactive test.
