# Windows measurement package

[measure-windows.yml](../../../.github/workflows/measure-windows.yml) builds it: [resize.c](../win32u-gl-resize/README.md),
[owners.c](../winewayland-owned-shadows/README.md) and, unchanged, dirty.cpp of
[Neutron](https://github.com/Nico-LaFoucate/neutron-wine/tree/v11.10-273/build/tests/dxgi-dirty-rects) (LGPL-2.1-or-later, its license is in the package).
Run `run-measure.bat` in the offline Windows VM, about three minutes. Only `result.txt` comes back.
