# Windows: the second version of the minimized window

L1 of [win32u-minimized-commands-v2](../../../patches/candidates/win32u-minimized-commands-v2/README.md), for the offline VM. Artifact `l1-minimized2` of "Build Windows measurement package", start `run-l1.bat`, the result is `result-l1-minimized2.txt`. One minute, no clicks, no change of the resolution.

- **minimized-test** is test_restore_maximized() of the patch, 46 cases. In the 24 cases of [the first version](../windows-l1-minimized-2027-01-02/README.md) nothing is different. The others have SW_SHOWNOACTIVATE, SW_SHOWMAXIMIZED and SW_SHOWMINIMIZED with SetWindowPlacement(), and a window that refuses to be restored. Their values are from [the measurement of refused commands](../win32u-minimized-commands/README.md#a-command-is-refused-r184). That one had top-level windows, the test has children. Wanted are 0 failures.
- **placement-commands** is a measurement, nothing in it is right or wrong: all twelve commands of SetWindowPlacement(), for a window that is normal or maximized, minimized or not. 96 cases. The patch treats all of them alike, but only five are measured.

## Results, 2027-01-02

Windows 10 (19045.6466) and Windows 11 (26300.10251), x86_64 and i686. [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt).

- **minimized-test: 439 tests, 0 failures** in all four. L1 is reached.
- **placement-commands:** all four runs are the same to the last line. [What they say](../win32u-minimized-commands/README.md#all-commands-of-setwindowplacement).
