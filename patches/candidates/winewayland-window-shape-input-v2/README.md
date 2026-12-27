# winewayland-window-shape-input, v2

For the build pr14-core-8, instead of [v1](../winewayland-window-shape-input/README.md), which stays as it is. Problem and cause are explained there. Not in `patches/series`.
Written after the eleventh review, R69 to R72.

In plain words: the compositor gets a drawing of the parts of a window that take the mouse. v1 made that drawing too coarse for complicated windows, could lose it, and did not always hand it in with the
picture that it belongs to.

## What is new

| | v1 | v2 |
| --- | --- | --- |
| R69, a shape with more than 2048 parts | each line from its first to its last pixel. A hole of 201 points was closed | only gaps of 1 point are filled, then 2, 4, 8 until it fits |
| R70, no memory for the parts | the window took the mouse everywhere, until its shape changed again | the old shape stays, the next flush tries again. The same if the compositor object can't be made |
| R71, commits by others than the window surface (OpenGL, Vulkan, the empty first buffer, a moved window) | the region was checked only in one place | one function reconfigures the surface and checks the region, all commits of contents use it. The region is set after the role, when the scale is known |
| alpha 0 for the whole window | took the mouse | lets it through, as [measured on Windows](../../../docs/wine-repro/windows-measure-shape-2026-12-27/README.md) |

**Why there is a limit at all.** The parts are requests in one connection. Measured with Weston ([region-cost.c](../../../docs/wine-repro/winewayland-window-shape-input/README.md)): 2048 parts cost
4.3 ms, 4096 20.8 ms, 8192 52.6 ms, and 16384 break the connection, which ends the program. So a checkerboard of single pixels can't be given exactly. What is lost is told in a WARN.

**R72, fractions of a scale.** wl_region has whole units. At a scale of 1.25 to 2 a pixel within 2 points of an edge can go to the wrong window. A part thinner than a unit keeps
one unit. That is a limit of the protocol, not corrected.

## Measured, 2026-12-27, container

[shape-rects.sh](../../../docs/wine-repro/winewayland-window-shape-input/README.md) runs the function of the driver itself with address and undefined behavior checks, 6000 random shapes:

| | v1 | v2 |
| --- | --- | --- |
| shapes with a pixel that is wrong, though not next to a filled gap | 335 | 0 |
| big hole with a dithered edge | wrong up to 64 points from an edge | 1 |
| checkerboard 640x100 | 1 | 1 |

[hit-paths.c](../../../docs/wine-repro/winewayland-window-shape-input/README.md) in Weston, mouse from the compositor, x86_64 and i686: 12 cases of shapes, 10 of order, 7 of life. The same as v1 but for the hole in the dithered window and
alpha 0 for the whole window, where v2 is right. A scale of 1.5: the same as 1.
With every second allocation failing ([fail-shape.c](../../../docs/wine-repro/winewayland-window-shape-input/fail-shape.c)) v1 gives "top" for the hidden half, v2 is right after the next flush.
In the log of the protocol ([region-log.py](../../../docs/wine-repro/winewayland-window-shape-input/region-log.py)) each of three surfaces that a window had one after another has its region at its first image.

## Open

- A constant alpha of 0 in UpdateLayeredWindow() still takes the mouse. Not measured on Windows yet, hit-paths.c does it.
- WindowFromPoint() doesn't know alpha 0 and the color key, with every driver. Not part of this patch.
- One GL client surface above a window with a region: only read, no test.
- Cross review, KWin, Inventor and AutoCAD.

<!-- winum-test: l1 -->
