# GPU areas in the order of their windows

Status: candidate, reviewed on 2026-12-28 without a finding. Not in patches/series. On pr14-core-8, before
[winewayland-gl-hidden-swap](../winewayland-gl-hidden-swap/README.md). Step 3 of
[the consolidation](../../../docs/compatibility/consolidation.md), without A09.

In step6 and builds before it, as a part of the whole. That was right in AutoCAD and Inventor on KDE with step5 (2026-12-28). That says that nothing got worse, not that this patch was tested by itself.

In plain words: when two pictures from the graphics card overlap, the upper window has to be seen. Until now it was the one that didn't draw last.

## Where it comes from

| Part | From |
| --- | --- |
| the order of the windows, its generation counter, owned windows above | our released [winewayland-client-subsurface-zorder](../../winewayland-client-subsurface-zorder.patch), as it is |
| hidden when covered as a whole; the last presenter of a window counts; one list for the whole process | krokosik, pull request 14 (B02, B03), unchanged in what they decide |
| windows of another process are ordered too | the idea of A01 (Codex). Written new and smaller: the list of B03 has these windows already, so the container surfaces and the second list of A01 are not needed |

What A01 does more: a hidden window of another process comes back with its old picture. Here it is empty until its next frame. **[?]** Windows is empty then too in [K1-N2](../../../docs/wine-repro/wayland-k1/README.md#k1-n2-observations), with the
generic OpenGL. AutoCAD's Home page needed A01, so it has to be looked at there.

## Measured, 2026-12-27, container, x86_64 and i686

| | pr14-core-8 | with this |
| --- | --- | --- |
| [child-order](../../../docs/wine-repro/winewayland-child-order/README.md), 80 points | 12 wrong | **3 wrong**, all three a panel that covers a part: step 4 |
| [hit-paths](../../../docs/wine-repro/winewayland-window-shape-input/README.md) `order`: which window gets the mouse | in several cases another window than the upper one | the upper one. An owned window that is raised above another owned window now goes there on the screen too |
| [order-race](../../../docs/wine-repro/winewayland-child-order/README.md) `storm` | **hangs, 3 of 3**: three threads wait for two locks | doesn't hang while the windows change |
| cycles.c, 22 ends, foreign.c, dialog-owner.c | | as before |

17 of the 44 runs of cycles.c had to be repeated: two series had run at once with other tests, and these programs hadn't even started within the limit. Alone all were right.

**The hang** is in every build with B02 and without v3. win32u holds the lock of the client surfaces and asks the driver, which takes the lock of the windows. When the surface of a main window gets another role the driver held its own lock and called
win32u. The threads were seen waiting in the hanging process. v3 had removed that call for the same reason, and it comes back with it.

## Open

- A panel over a part: step 4 (winewayland-client-clip) cuts at one rectangle only, so the three points are **still wrong**.
- A09: a new, still empty area in front of an old one.
- The list of windows is read again after each change of an order. In a window with very many children, not measured.
- No graphics card yet, and neither program.
