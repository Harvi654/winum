# Windows: from which version on a program gets the padding of the frame

For [the edges](../winewayland-window-edges/README.md). Built by `measure-windows.yml` as the artifact `windows-measure-border`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM. 100%.
2. Run `run-measure.bat`. About one minute, windows appear and disappear.
3. Send back `result.txt`. It has the version of Windows and numbers.

[frame-state.c](../winewayland-window-edges/frame-state.c), made for Windows 5.2, 6.0, 6.1, 6.2 and 10.0, each in 64 and 32 bits. New since [the first package](../windows-measure-frame-2026-12-27/README.md): the structure without its last field, the values for a DPI, five more sizes,
and a window that leaves iPaddedBorderWidth free left, right and below.

The question is where it begins: [win32u-padded-border](../../../patches/candidates/win32u-padded-border/README.md) takes 6.1, as Wine's own test, built for 6.0, expects 0. **Not run yet.**
