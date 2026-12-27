# Windows: who gets the mouse, and which window is on top

For R74 and for the dialogs that go behind their owner. Built by `measure-windows.yml` as the artifact `windows-measure-order`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM.
2. Run `run-measure.bat` and don't touch the mouse. About three minutes.
3. Send back `result.txt`. It has the version of Windows, positions, and the words top, below, between, nobody.

| Program | What it asks |
| --- | --- |
| [hit-paths.c](../winewayland-window-shape-input/README.md) | which window WindowFromPoint(), a move and a click find: 12 kinds of shapes, 10 orders of windows, 7 changes in the life of a window |
| [dialog-owner.c](../winewayland-dialog-owner/README.md) | whether a dialog stays visible above its owner after a click on the owner, 8 cases |

Nothing is expected beforehand. What Windows prints is what is right. **Not run yet.**
