# The small package for Windows, 2026-12-31

`run-measure.bat` writes `result-small.txt`. Don't touch the mouse or the keyboard until it says "Done", about two or three minutes. Built by [measure-windows.yml](../../../.github/workflows/measure-windows.yml), artifact `windows-measure-small`. Offline VM, 64 and 32 bit.

| Program | Question |
| --- | --- |
| [filter-queue](../server-last-mousemove/README.md) | how many mouse moves wait if a program reads only other messages. The first run read too early, this version waits (R114) |
| [ulw-failed](../win32u-ulw-failed/README.md) | cases 18 to 20 are new: a layered window with nothing to draw that is moved, made larger, or has the DC of a window as its source (R124) |
| [cursor-destroyed](../winewayland-cursor-lost/README.md) | is a cursor that the pointer has really gone after DestroyCursor(), and can its picture still be read |

The three programs ran in Wine on Wayland before, and end there. None of them changes who owns a window, so not the thing that hung Windows 11 on 2026-12-30.

## Results

Run 52871967942, offline VMs, everything came to its end: [Windows 10](result-windows10.txt) (10.0.19045.6466) and [Windows 11](result-windows11.txt) (10.0.26300.10251), each in less than two minutes.

| | Windows 10 and 11, 64 and 32 bit |
| --- | --- |
| filter-queue | **valid now, 21 of 21 right in all four runs.** One move waits, whichever way the program reads, also after 1000, and it is the last one. So the mistake of our first patch (R114) was one, and version 2 does what Windows does |
| ulw-failed 18, as 11 and moved | TRUE, at the new place, the old picture |
| ulw-failed 19, as 11 and larger | TRUE, 140x120, nothing is seen |
| ulw-failed 20, as 11 from the DC of a window | TRUE, nothing changes. All three as with [win32u-layered-empty-part](../../../patches/candidates/win32u-layered-empty-part/README.md) |
| cursor-destroyed, in use | DestroyCursor() returns FALSE, the picture can't be read anymore, **and it is still the cursor of the thread and of the pointer, "shown"**. That lasts at least until the window is hidden and shown. Afterwards it is another cursor in 8 of 12 cases, which ones differs from run to run |
| cursor-destroyed, not in use | returns TRUE, the cursor is gone |

Wine is the same but for two small things: if another thread destroys the cursor, Wine returns TRUE and Windows FALSE, and DestroyCursor() for one that is gone sets the error 1402 on Windows and none in Wine. No program is known to need them.
