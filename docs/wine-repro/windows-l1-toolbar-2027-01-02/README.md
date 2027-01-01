# Windows: the test of comctl32-toolbar-wrap-width, version 2

Less than a minute, no network. Run `run-l1.bat` in the offline VM, Windows 10 and 11, and send `result-l1-toolbar2.txt`. Artifact `l1-toolbar2` of "Build Windows measurement package". A window with a toolbar is shown for a moment, the resolution of the screen isn't touched. The protection of Windows stays on.

The same as [the first one](../windows-l1-toolbar-2027-01-01/README.md), which passed. Its test now also looks at the result of each step, see [comctl32-toolbar-wrap-width-v2](../../../patches/candidates/comctl32-toolbar-wrap-width-v2/README.md). Expected: `0 failures` and `exit 0`, twice. The last line is `END`.

Wine, KWin, x86_64 and i686: 16919 tests, 32 todo, 0 failures.
