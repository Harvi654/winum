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

## Results, 2026-12-30

Run 52848959751, offline VMs, everything came to its end: [Windows 10](result-windows10.txt) (10.0.19045.6466) in under 3 minutes, [Windows 11](result-windows11.txt) (10.0.26300.10251) in 2.

| | Windows 10 | Windows 11 |
| --- | --- | --- |
| last-move, two moves, 64 and 32 bit | lost 0 of 400 | lost 0 of 400 |
| last-move, wheel | lost 22 and 22 of 200 | lost 4 and 5 of 200 |
| ulw-failed, 18 cases | the same in all four runs | |
| layered-parts, what is seen, 20 cases of 54 | the same in all four runs, and as Wine with win32u-narrow-shape | |
| layered-parts, mouse messages where green is seen | 109 of 152 heard | 147 of 152 heard |
| filter-queue | **not valid** | **not valid** |

- **filter-queue read the queue too early.** Windows puts a move into the queue some time after SetCursorPos() returns, often the queue was still empty. All 21 "BAD" are the test's fault. What can be used: never more than 1 move was waiting, also after 1000. It waits now, and has to run again.
- **The missing mouse messages of layered-parts** are at other points in each run. On Windows 11 each point was heard in one of the two runs, on Windows 10 all but seven. No message came where nothing is seen. The program waits 40 ms, that the machine is slower than that is a guess **[?]**.
