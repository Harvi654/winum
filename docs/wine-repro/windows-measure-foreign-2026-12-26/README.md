# Windows measurement package, second run of foreign.c

[measure-windows.yml](../../../.github/workflows/measure-windows.yml) builds it: [foreign.c and batch.c](../win32u-gl-foreign-window/README.md).
Run `run-measure.bat` in the offline Windows VM, about two minutes. Only `result.txt` comes back.

The [first run](../windows-measure-gl-2026-12-26/README.md) gave 4 of 4 for every case, but that foreign.c did not check that its own steps worked (R65). This
one stops with INVALID when a step fails. A result counts only with `9 cases measured` and `exit 0`.

Built by run 52115018655. (Run 51998162964 was cancelled, the mirror with the compilers was too slow.)

## Results, 2026-12-27

Windows 10 19045 ([result-10.txt](result-10.txt)) and Windows 11 26300 ([result-11.txt](result-11.txt)), GDI Generic, x86_64 and i686:

- **foreign.c:** `9 cases measured`, `exit 0`, in all eight runs. In every case the front buffer and the screen have the last frame, 4 of 4 quarters, for an own window and
  for one of another process. This replaces the provisional result of the first run, and it is what win32u-gl-foreign-window-v2 gives.
- **batch.c:** the number of handles stays 0 all the time, glViewport() costs nothing that can be measured. GDI Generic draws without a graphics card, so this says nothing about
  the handles or the speed of a real Windows driver.
