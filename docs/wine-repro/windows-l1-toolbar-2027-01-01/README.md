# Windows: the test of comctl32-toolbar-wrap-width

Less than a minute, no network. Run `run-l1.bat` in the offline VM, Windows 10 and 11, and send `result-l1-toolbar.txt`. Artifact `l1-toolbar` of "Build Windows measurement package". A window with a toolbar is shown for a moment, the resolution of the screen isn't touched. The protection of Windows stays on.

**toolbar-test.exe** is Wine's test of the toolbar with the new test_wrap_width(), from [comctl32-toolbar-wrap-width](../../../patches/candidates/comctl32-toolbar-wrap-width/README.md), and those of the two toolbar patches that are in patches/series. Expected: `0 failures` and `exit 0`, twice. The last line is `END`.

Wine, 2027-01-01, Weston, x86_64 and i686: 11907 tests, 32 todo, 0 failures. Without the patch 37 failures, 28 of them in the new test.

## Results

**Passed on Windows 10 (19045.6466) and Windows 11 (26300.10251), 2027-01-01:** 11907 tests, 0 failures, exit 0, x86_64 and i686. [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt).
