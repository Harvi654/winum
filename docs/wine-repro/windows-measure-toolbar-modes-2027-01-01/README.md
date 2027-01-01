# Windows: how far a toolbar lets its last button reach, and the mode of the screen

About two minutes, no network. Run `run-measure.bat` in the offline VM, Windows 10 and 11, and send `result-toolbar-modes.txt`. Artifact `measure-toolbar-modes` of "Build Windows measurement package". The protection of Windows stays on.

1. [wrap-width.exe](../comctl32-toolbar-wrap-width/README.md), 31 toolbars, with the common controls 5 and 6, x86_64 and i686. It shows nothing and has no expected values. `doesn't come back` in a line is a result too.
2. [mode-flush.exe](../win32u-scaled-surface/README.md), the program that ends early in Wine 11.23. It changes the resolution for 15 seconds, twice. Expected on Windows: `DONE`.

The last line is `END`.
