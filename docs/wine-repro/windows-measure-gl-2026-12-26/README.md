# Windows measurement package for OpenGL

[measure-windows.yml](../../../.github/workflows/measure-windows.yml) builds it: [foreign.c](../win32u-gl-foreign-window/README.md),
[resize.c](../win32u-gl-resize/README.md) `edges` and [owners.c](../winewayland-owned-shadows/README.md) `chain`.
Run `run-measure.bat` in the offline Windows VM, about two minutes. Only `result.txt` comes back.

The VM has no graphics driver, so this measures GDI Generic. A Windows with a real driver is needed as well.

Questions:

- foreign: does a frame stay in the window when the context goes elsewhere and comes back? Which size has the first frame after another process changed the window?
- edges: to which corner is a frame aligned that was drawn before a change of the size (R51)?
- chain: is the popup visible while the main window is hidden and the panel, its owner, is shown (R40)?

Not run yet.
