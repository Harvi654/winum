# shadows.c: shadows shown before or after their panel

A main window owns a panel, the panel owns four layered windows of the sizes seen in Inventor. Results are in
[winewayland-nearest-visible-owner](../../../patches/candidates/winewayland-nearest-visible-owner/README.md).

    x86_64-w64-mingw32-gcc -O2 -o shadows.exe shadows.c
    WINEDEBUG=-all,trace+waylanddrv wine shadows.exe before activate 2>&1 | grep -cE 'make_toplevel'

Modes: `before`, `after`, `hidden`, each with or without `activate`.
