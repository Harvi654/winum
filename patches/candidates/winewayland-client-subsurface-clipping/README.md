# Local GL client clipping trial

Base 144ea4e5aedb584794ced4f9b818ab5baf76158a, Wine 11.23. The first
series entry is already on that base. Apply only the second after it.
See the [patch page](../../../docs/patches/winewayland-client-subsurface-clipping.md)
for limits and the [reference](../../../docs/wine-repro/winewayland-client-subsurface-clipping/README.md).

The test-client-clip workflow builds the overlay, checks compositor pixels
against both offline references, runs paired X11 suites and the KWin
stack, churn and unit controls. The normal Build Wine artifact lacks this
candidate. Use client-clip-wine only. Hold for CI, independent review and
physical KDE checks. No change to the collection.
