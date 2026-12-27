# Windows measurement package, the mouse over invisible parts of a window

[measure-windows.yml](../../../.github/workflows/measure-windows.yml) builds it: [shape-input.c](../winewayland-window-shape-input/README.md).
Run `run-measure.bat` in the offline Windows VM, less than a minute, and don't touch the mouse. Only `result.txt` comes back. A result counts only with
`16 cases measured` and `exit 0`.

`under-cursor64.exe` in the package is not for Windows. [under-cursor.sh](../winewayland-window-shape-input/README.md) runs it next to Inventor in Wine.

Built by run 52124942212. Not run yet.
