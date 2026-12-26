# shadows.c: shadows shown before or after their panel

A main window owns a panel, the panel owns four layered windows of the sizes seen in Inventor. Results are in
[winewayland-nearest-visible-owner](../../../patches/candidates/winewayland-nearest-visible-owner/README.md).

    x86_64-w64-mingw32-gcc -O2 -o shadows.exe shadows.c
    WINEDEBUG=-all,trace+waylanddrv wine shadows.exe before activate 2>&1 | grep -cE 'make_toplevel'

Modes: `before`, `after`, `hidden`, each with or without `activate`.

# owners.c: the owner is hidden, disabled, minimized or not active

A main window owns a panel, the panel owns a popup. Prints for each step what the program sees. Cases: `hidden`,
`later`, `disabled`, `minimized`, `activate`, `moved`, `newowner`. Results are in
[winewayland-nearest-visible-owner-v2](../../../patches/candidates/winewayland-nearest-visible-owner-v2/README.md) and, for `chain`,
[v3](../../../patches/candidates/winewayland-nearest-visible-owner-v3/README.md).

    x86_64-w64-mingw32-gcc -O2 -o owners.exe owners.c
    owners.exe hidden

Measured on [Windows 10 and 11](../windows-measure-2026-12-26/README.md). On Wayland the
trace shows the rest: `WINEDEBUG=-all,trace+waylanddrv WAYLAND_DEBUG=1`, lines `OWNERS` mark the steps.
