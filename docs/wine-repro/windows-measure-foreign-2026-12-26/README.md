# Windows measurement package, second run of foreign.c

[measure-windows.yml](../../../.github/workflows/measure-windows.yml) builds it: [foreign.c and batch.c](../win32u-gl-foreign-window/README.md).
Run `run-measure.bat` in the offline Windows VM, about two minutes. Only `result.txt` comes back.

The [first run](../windows-measure-gl-2026-12-26/README.md) gave 4 of 4 for every case, but that foreign.c did not check that its own steps worked (R65). This
one stops with INVALID when a step fails. A result counts only with `9 cases measured` and `exit 0`.

Built by run 52115018655. Not run yet. (Run 51998162964 was cancelled, the mirror with the compilers was too slow.)
