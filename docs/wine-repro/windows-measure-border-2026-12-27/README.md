# Windows: from which version on a program gets the padding of the frame

For [the edges](../winewayland-window-edges/README.md). Built by `measure-windows.yml` as the artifact `windows-measure-border`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM. 100%.
2. Run `run-measure.bat`. About one minute, windows appear and disappear.
3. Send back `result.txt`. It has the version of Windows and numbers.

[frame-state.c](../winewayland-window-edges/frame-state.c), made for Windows 5.2, 6.0, 6.1 and 6.2, each in 64 and 32 bits. New since [the first package](../windows-measure-frame-2026-12-27/README.md): the structure without its last field, the values for a DPI, five more sizes,
and a window that leaves iPaddedBorderWidth free left, right and below.

The question was where it begins: [win32u-padded-border](../../../patches/candidates/win32u-padded-border/README.md) had assumed 6.1.

## Results, 2026-12-27

[Windows 10](result-windows10.txt) 19045 at 1920x1080, [Windows 11](result-windows11.txt) 26300 at 1280x800. x86_64 and i686 are the same.

| made for | iBorderWidth, iPaddedBorderWidth | SM_CXFRAME, SM_CXPADDEDBORDER | caption without a sizing frame | iPaddedBorderWidth left free |
| --- | --- | --- | --- | --- |
| 5.2 | 5, 0 | 8, 0 | 3 | nothing to drag |
| 6.0, 6.1, 6.2 | 1, 4 | 4, 4 | 8 | 4 points left, right and below can be dragged |

- **It begins with 6.0.** 6.0, 6.1 and 6.2 are the same.
- The functions that take a DPI give border and padding apart to all, also to 5.2: 1 and 4 for 96, 2 and 6 for 144, 2 and 8 for 192.
- The structure without its last field, SystemParametersInfoA(): the padding is **not** added to the border for 6.0 and later, 1. For 5.2 it is 5.
- SM_CXFULLSCREEN, SM_CXMIN, SM_CYMIN, SM_CXMAXTRACK and SM_CYMAXTRACK don't depend on the version.
- 10.0 didn't start, 0xc000007b, on both, and showed a message. That is how this package made it, not a result. Left out of the package since.
