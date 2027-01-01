# Windows: the test of comctl32-toolbar-wrap-width, version 2

Less than a minute, no network. Run `run-l1.bat` in the offline VM, Windows 10 and 11, and send `result-l1-toolbar2.txt`. Artifact `l1-toolbar2` of "Build Windows measurement package". A window with a toolbar is shown for a moment, the resolution of the screen isn't touched. The protection of Windows stays on.

The same as [the first one](../windows-l1-toolbar-2027-01-01/README.md), which passed. Its test now also looks at the result of each step, see [comctl32-toolbar-wrap-width-v2](../../../patches/candidates/comctl32-toolbar-wrap-width-v2/README.md). Expected: `0 failures` and `exit 0`, twice. The last line is `END`.

Wine, KWin, x86_64 and i686: 16919 tests, 32 todo, 0 failures.

## Results

**Passed on Windows 10 (19045.6466) and Windows 11 (26300.10251), 2027-01-01:** 16907 tests, 0 failures, exit 0, x86_64 and i686. [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt).

**Why Wine has 12 more.** The test looks at each button of the first row and at the one after it, so a row with one more button is one more check. A toolbar with CCS_NOPARENTALIGN alone keeps its own width on Windows and gets the one of the parent in Wine, 5 more, a [difference that is known](../../../patches/candidates/comctl32-toolbar-wrap-width/README.md#open). Calculated from the widths of the windows, which are the same in both, that is one more button in 3 of its 20 cases: a popup of 184 and of 207, and a window with a frame of 200. Each is looked at twice, with common controls 5 and 6: 12.
