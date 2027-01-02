# A command gives a minimized window the wrong state, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step37, not in patches/series. It takes the place of [version 1](../win32u-minimized-commands/README.md), which stays as it is in step35 and step36.

In plain words: a program puts its window back to the place and the state it had at its last end. If the window is minimized at that moment, Wine could make a maximized one of it, where Windows makes a normal one.

## What is different

**R184 of the [review of step35](../../../docs/compatibility/review-step35.md),** [measured on Windows 10 and 11](../../../docs/wine-repro/win32u-minimized-commands/README.md#a-command-is-refused-r184). SetWindowPlacement() has a simple rule there: **a minimized window forgets that it was maximized, and only the flags of the call count.** That is so if the window refuses to be restored, too.

Version 1 did that for SW_SHOWNORMAL and SW_RESTORE alone. So

- what the review asked about was right already: after a refused SetWindowPlacement() with flags 0 the window comes back normal on Windows too;
- with SW_SHOWNOACTIVATE version 1 made a maximized window. **That is a fault of version 1,** Wine 11.23 makes a normal one, as Windows;
- with SW_SHOWMINIMIZED, and with SW_SHOWMAXIMIZED if it is refused, the window still knew that it was maximized. Wine 11.23 has that fault too.

The patch gets simpler by it: one line without a list of commands. ShowWindow() is as in version 1.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the place of version 1 with --fuzz=0, builds here without a warning |
| L1 | test_restore_maximized() has 46 cases now. **Passed on Windows 10 and 11, x86_64 and i686,** 439 tests, 0 failures, 2027-01-02 ([results](../../../docs/wine-repro/windows-l1-minimized2-2027-01-02/README.md#results-2027-01-02)) |
| L2 | here in KWin the new test has no failure in 439 tests, version 1 has 22, Wine 11.23 has 60. user32 win in KWin and msg in Weston fail in the same lines as with step36. X11: with step37 |
| L3 | [refused commands](../../../docs/wine-repro/win32u-minimized-commands/README.md#a-command-is-refused-r184): state, flags and place as in Windows in **90 of 90** cases, version 1 in 81. [All twelve commands](../../../docs/wine-repro/win32u-minimized-commands/README.md#all-commands-of-setwindowplacement) for a minimized window: 48 of 48 |
| L4 | waits |

## Open

- Four cases of a window that **isn't** minimized are other than on Windows, [the table](../../../docs/wine-repro/win32u-minimized-commands/README.md#all-commands-of-setwindowplacement). Wine has done that before, and this patch doesn't touch it.

<!-- winum-test: l1 -->
