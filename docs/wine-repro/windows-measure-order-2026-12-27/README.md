# Windows: who gets the mouse, and which window is on top

For R74, for the dialogs that go behind their owner, and for step 3 of the consolidation. Built by `measure-windows.yml` at a4f230c, run 52145304379, as the artifact `windows-measure-order`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM.
2. Run `run-measure.bat` and don't touch the mouse. About four minutes.
3. Send back `result.txt`. It has the version of Windows, positions, and the words top, below, between, nobody, and names of colors.

| Program | What it asks |
| --- | --- |
| [hit-paths.c](../winewayland-window-shape-input/README.md) | which window WindowFromPoint(), a move and a click find: 12 kinds of shapes, 10 orders of windows, 7 changes in the life of a window |
| [child-order.c](../winewayland-child-order/README.md) | which of several overlapping windows can be seen after all have drawn: OpenGL, GDI, a popup, another process. 24 cases |
| [dialog-owner.c](../winewayland-dialog-owner/README.md) | whether a dialog stays visible above its owner after a click on the owner, 8 cases |

Nothing is expected beforehand. What Windows prints is what is right. 

## Results, 2026-12-27

[Windows 10](result-windows10.txt) 19045 and [Windows 11](result-windows11.txt) 26300 are the same to the byte, and x86_64 and i686 too.

- **child-order:** 79 of 80 points are as the order of the windows says. A panel over a part cuts the graphics. The one that differs, 60,60 in "an owned popup": the window inside of the window was hidden just before, and nothing had drawn there since, so its old
  picture is still seen. Right after everything has drawn. The program asks one step too early there.
- **dialog-owner:** a dialog with an owner stays 100% visible after a click on the owner, also if the owner is a panel, a hidden window, or disabled. Without an owner it goes below.
- **hit-paths:** see [its page](../winewayland-window-shape-input/README.md). The two INVALID lines are a wrong assumption of the program: after a click through HTTRANSPARENT the window between isn't directly below any more. The points were measured all the same.
