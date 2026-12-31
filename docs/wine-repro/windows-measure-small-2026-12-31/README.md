# The small package for Windows, 2026-12-31

`run-measure.bat` writes `result-small.txt`. Don't touch the mouse or the keyboard until it says "Done", about two or three minutes. Built by [measure-windows.yml](../../../.github/workflows/measure-windows.yml), artifact `windows-measure-small`. Offline VM, 64 and 32 bit.

| Program | Question |
| --- | --- |
| [filter-queue](../server-last-mousemove/README.md) | how many mouse moves wait if a program reads only other messages. The first run read too early, this version waits (R114) |
| [ulw-failed](../win32u-ulw-failed/README.md) | cases 18 to 20 are new: a layered window with nothing to draw that is moved, made larger, or has the DC of a window as its source (R124) |
| [cursor-destroyed](../winewayland-cursor-lost/README.md) | is a cursor that the pointer has really gone after DestroyCursor(), and can its picture still be read |

The three programs ran in Wine on Wayland before, and end there. None of them changes who owns a window, so not the thing that hung Windows 11 on 2026-12-30.

## Results

Not run yet.
