# Windows measurement package, the mouse over invisible parts of a window

[measure-windows.yml](../../../.github/workflows/measure-windows.yml) builds it: [shape-input.c](../winewayland-window-shape-input/README.md).
Run `run-measure.bat` in the offline Windows VM, less than a minute, and don't touch the mouse. Only `result.txt` comes back. A result counts only with
`16 cases measured` and `exit 0`.

`under-cursor64.exe` in the package is not for Windows. [under-cursor.sh](../winewayland-window-shape-input/README.md) runs it next to Inventor in Wine.

Built by run 52124942212.

## Result, 2026-12-27

[Windows 10 (19045)](result-10.txt) and [Windows 11 (26300)](result-11.txt), 64 and 32 bit: all four the same, `16 cases measured`, `exit 0`.
Pixels outside of the region, with alpha 0 and of the color key let the mouse through, also with SendInput(). Alpha 1 does not. A layered window with alpha 0 as a whole lets it through
everywhere, with 128 nowhere.
