# The short package for Windows, 2026-12-30

`run-measure.bat` writes `result-quick.txt`. Don't touch the mouse or the keyboard until it says "Done". Built by [measure-windows.yml](../../../.github/workflows/measure-windows.yml), artifact `windows-measure-quick`.

It replaces `run-quick.bat` of layered-parts. That one didn't come to an end on Windows 10. **Source:** last-move.exe, the white window, waited for a lost message by calling Sleep(1) 1000 times. A call takes up to 16 ms on Windows, so a lost round could take 16 seconds instead of 1, and 200 of them close to an hour. Whether many rounds were lost on that machine isn't known, the result will say it.

Now each program looks at the clock, and has a second thread that ends it with a line that begins with INVALID. Everything together takes at most 20 minutes, on a fast machine about 4.

**Don't use the first package, run 52842760438.** It had child-owner as well, and that one hangs Windows 11 as a whole. It is taken out, see [its page](../winewayland-dialog-owner/README.md).

| Program | Question |
| --- | --- |
| [filter-queue](../server-last-mousemove/README.md) | how many mouse moves wait if a program reads only other messages |
| [last-move](../server-last-mousemove/README.md) | is the last move or a turn of the wheel ever lost |
| [ulw-failed](../win32u-ulw-failed/README.md) | what is left of a layered window if its new picture can't be used |
| [layered-parts](../winewayland-layered-parts/README.md) | narrow layered windows, the cases that matter most |
