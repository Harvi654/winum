# Windows measurement package

[measure-windows.yml](../../../.github/workflows/measure-windows.yml) builds it: [resize.c](../win32u-gl-resize/README.md),
[owners.c](../winewayland-owned-shadows/README.md) and, unchanged, dirty.cpp of
[Neutron](https://github.com/Nico-LaFoucate/neutron-wine/tree/v11.10-273/build/tests/dxgi-dirty-rects) (LGPL-2.1-or-later, its license is in the package).
Run `run-measure.bat` in the offline Windows VM, about three minutes. Only `result.txt` comes back.

## Results, 2026-12-26

[Windows 10](result-10.txt) (19045) and [Windows 11](result-11.txt) (26300), virtual machines without a graphics driver. Both gave the same,
apart from the version and two black pixels.

- **resize.c** with GDI Generic, the software OpenGL of Windows, x86_64 and i686, in one process and in two: a frame drawn before the window grew is
  kept and shown, the new part is black. The old frame is at the **bottom**. Left or right can't be told from the four places (R51), `resize.exe edges` is made for that. "smaller" keeps it too, but its four places
  fit to top and bottom, so it does not tell which. How a driver of a graphics card does it is not known.
- **resize.c formats**: not measured. GDI Generic has no `wglGetPixelFormatAttribivARB`. It needs Windows with a real driver.
- **owners.c**: 7 cases. Our build shows the program the same in 6. In `minimized` Windows hides the popup of a minimized main window, and nothing of
  the program is active. Wine leaves the popup visible and active, the released winum-11.23 too.
- **dirty.cpp**: 11 cases, 7 with DirectComposition and 4 without. No difference in the presented buffer was reported in any of them, 4 of 4 without
  DirectComposition pass. The 7 others fail only in the comparison of the window, from the second or third frame on. Even
  whole frames fail there, so it can be the way the test reads the window (BitBlt of its DC). It says nothing about the screen.
  The test skips the comparison of a buffer silently if it can't read it (R52). The output does not say how many were read, so this is not a complete check of the buffers.
