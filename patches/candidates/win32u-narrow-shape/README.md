# win32u-narrow-shape

Status: **trial**, approved by the thirteenth review (R104) as a candidate for further validation. Not in patches/series. In step11 to step13.

In plain words: Wine notes for every point of a transparent window whether something is drawn there. For a strip of up to 8 points it mixed up two masks and noted nothing. Such a strip wasn't shown and the mouse went through it.

## The problem

Inventor 2027: the edge of the model tree can't be taken with the mouse, [layered-size](../../../docs/wine-repro/winewayland-layered-size/README.md). It is a layered window 5 points wide. It gets a picture of 5x3, is made 872 high and gets a picture of that size.

set_surface_shape_rect() in dlls/win32u/dce.c sets the bits of a rectangle in the shape of a surface. If both edges are in the same byte, it used `l_mask & r_mask`. r_mask has the bits after the right edge, so it has to be `l_mask & ~r_mask`. The branch for a rectangle over several bytes has it right.

The line is in Wine 11.23 without any patch. Windows wider than 8 points at the left edge of their surface don't come to it when all of their width is drawn.

## Validation

| Level | |
| --- | --- |
| L0 | applies to Wine 11.23 with --fuzz=0, the changed DLL builds here. Whole builds: step11, step11-trace, run 52554165814 |
| L1 | no Wine test yet. **layered-parts, 2026-12-30: what is seen of narrow windows, parts and regions is the same on Windows 10 and 11, 64 and 32 bit, and here.** Before that: on Windows 10 and 11 a first picture as large as the window is shown in full (layered-size case 1, 12 wide), and the maintainer's video shows Inventor's edge working along its whole length. The sequence itself, a narrow window with a second, larger picture and its size, was not measured there. A test in Wine's test suite is **not written yet**. **2026-12-29, Windows 11 has the sequence and all narrow cases as Wine with the patch,** [layered-parts](../../../docs/wine-repro/winewayland-layered-parts/README.md#windows-11-2026-12-29), 64 and 32 bit. Windows 10: only 1 and 2 wide were reached |
| L2 | with step10 and this patch: on-screen, dialog-owner (x86_64 and i686) and cursor-clip as on step10. The tests of win32u and user32 were not run |
| L3 | [shape-rect.c](../../../docs/wine-repro/winewayland-layered-size/shape-rect.c), all 3168 rectangles of a small bitmap: 864 lie inside of one byte, all of them were wrong, with the patch none. layered-size 5 and 8 wide, and [a WPF program](../../../docs/wine-repro/winewayland-layered-size/README.md) that does what Inventor does: right with the patch |
| L3, 2026-12-29 | [layered-parts](../../../docs/wine-repro/winewayland-layered-parts/README.md): 1 to 8 wide, narrow parts of a wide window and narrow regions, wrong on step10, all right with the patch. [splitter](../../../docs/wine-repro/winewayland-splitter/README.md), mode 6: the edge of Inventor without Inventor, wrong on step10, right with it |
| L4 | **Inventor 2027 on step11, 2026-12-29, DirectX 12 and 11, KDE, AMD:** the edge of the tree can be taken and dragged along its whole length, and the rest is fine, as the maintainer says. It follows slowly, as before. AutoCAD: only a short run on step11-trace |

## Open

- winex11 and the other drivers use the same shape. Not run.
- A report for Wine in words is possible: a layered window up to 8 pixels wide, updated a second time with a larger size, is not shown.
