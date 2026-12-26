# Windows measurement package for OpenGL

[measure-windows.yml](../../../.github/workflows/measure-windows.yml) builds it: [foreign.c](../win32u-gl-foreign-window/README.md),
[resize.c](../win32u-gl-resize/README.md) `edges` and [owners.c](../winewayland-owned-shadows/README.md) `chain`.
Run `run-measure.bat` in the offline Windows VM, about two minutes. Only `result.txt` comes back.

The VM has no graphics driver, so this measures GDI Generic. A Windows with a real driver is needed as well.

## Results, 2026-12-26

[Windows 10](result-10.txt) (19045) and [Windows 11](result-11.txt) (26300), virtual machines without a graphics driver, GDI Generic. The front
buffers are the same on both.

- **foreign.c**: all four corners are right in all 9 cases, front buffer and screen, x86_64 and i686, the window of the own process and of
  another one. So a window keeps the drawn frame when the context goes elsewhere, and the first frame after a change of the size
  is whole. win32u-gl-foreign-window does the same. **Provisional:** this foreign.c did not check that each of its steps worked (R65).
  The colors change with each frame, so an old frame can't be taken for the right one, but a switch that failed
  would not have been noticed. [Second run](../windows-measure-foreign-2026-12-26/README.md).
- **edges** answers R51: a frame drawn before a change of the size stays at the **left** and at the **bottom**. Larger: the new part is black, at the right side and at the top.
  Smaller: the right side and the top are cut off. Nothing is stretched. Our patch puts it at the left and at the top. x86_64 and
  i686, one process and two.
- **chain** (R40): the popup and the panel stay visible while the main window is hidden, all steps are the same as with our build.
- **hidden**: the same as before.
- Windows 11: something else covered a part of the window during `resize64.exe local edges`, and had the focus during `owners.exe hidden`. Its screen colors and
  the foreground window there do not count, the front buffer does.

GDI Generic is not the driver of a graphics card. How one aligns such a frame is still not known.
