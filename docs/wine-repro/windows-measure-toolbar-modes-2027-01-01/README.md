# Windows: how far a toolbar lets its last button reach, and the mode of the screen

About two minutes, no network. Run `run-measure.bat` in the offline VM, Windows 10 and 11, and send `result-toolbar-modes.txt`. Artifact `measure-toolbar-modes` of "Build Windows measurement package". The protection of Windows stays on.

1. [wrap-width.exe](../comctl32-toolbar-wrap-width/README.md), 31 toolbars, with the common controls 5 and 6, x86_64 and i686. It shows nothing and has no expected values. `doesn't come back` in a line is a result too.
2. [mode-flush.exe](../win32u-scaled-surface/README.md), the program that ends early in Wine 11.23. It changes the resolution for 15 seconds, twice. Expected on Windows: `DONE`.

The last line is `END`.

## Results

**Windows 10 (19045.6466) and Windows 11 (26300.10251), 2027-01-01.** [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt).

- **wrap-width:** both the same, with the common controls 5 and 6, x86_64 and i686. [What it says](../comctl32-toolbar-wrap-width/README.md).
- **mode-flush, Windows 10:** `DONE` after 765 and 750 changes of the mode, exit 0. The program doesn't end early there. **But the screen of the VM stayed black and froze,** with the virtio and with the QXL graphics. It came back slowly, and the maintainer had to restart it. 50 changes in a second are too much for it. **[?]** Whether Windows or the graphics of the VM froze isn't known.
- **mode-flush, Windows 11:** every change was refused, 2244 and 2172 times. So nothing was measured there.

**This package isn't to be run again.** mode-flush stays for Wine, where the modes are emulated.
