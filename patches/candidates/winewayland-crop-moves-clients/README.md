# The graphics stay in their place when the window is maximized

Status: candidate, reviewed on 2026-12-28 (R84, corrected in winewayland-client-clip-v2). Not in patches/series. In step3-fit. After winewayland-client-surface-order.

In step6 and builds before it, as a part of the whole. That was right in AutoCAD and Inventor on KDE with step5 (2026-12-28). That says that nothing got worse, not that this patch was tested by itself.

In plain words: the frame of a maximized window lies outside of the screen, so Wine cuts it off. The areas from the graphics card were put in their place before the cut, and stayed there. They were wrong by the width of the frame until something new was drawn.

The crop of the surface is krokosik's (pull request 14, B10), and right. `wayland_surface_reconfigure_geometry()` changes it when the configure event is acknowledged, that is later than win32u's update of the client surfaces. The patch moves them along with it.

- [frame-switch](../../../docs/wine-repro/winewayland-window-edges/README.md): 6 of 20 states wrong before, 0 with the patch. x86_64 with frames of 8, i686 with 4.
- The same as before, x86_64: child-order 3 of 80, hit-paths, dialog-owner, windows of another process 9 of 9, order-race.
- L1: none possible, it is the Wayland driver.
- Open: AutoCAD and Inventor. An owned window that is a subsurface has the same origin and isn't moved by this.
