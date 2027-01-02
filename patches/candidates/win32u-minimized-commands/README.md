# What a command makes of a minimized window

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step35, not in patches/series.

In plain words: a window was maximized and is in the task bar now. A program asks for a **normal** window, and Wine gave it the maximized one.

## The problem

Found on Windows 2027-01-01 with window-states, then [measured for 14 commands](../../../docs/wine-repro/win32u-minimized-commands/README.md), Windows 10 and 11, both architectures, all four the same. Wine 11.23 has it with winex11 too. In Wayland it was hidden until [a minimized window stays minimized](../winewayland-minimized-stays/README.md).

For a window that was maximized when it was minimized:

| | Windows | Wine 11.23 |
| --- | --- | --- |
| ShowWindow(SW_SHOWNORMAL), SW_SHOWDEFAULT | **normal,** WPF_RESTORETOMAXIMIZED is still set | maximized |
| ShowWindow(SW_SHOWNOACTIVATE) | **maximized** | normal |
| SetWindowPlacement() with SW_SHOWNORMAL or SW_RESTORE, whatever the flags are | **normal,** the flag is gone | maximized |
| SW_RESTORE, SC_RESTORE, SW_SHOWMAXIMIZED | maximized | the same |
| SW_SHOW, SW_SHOWNA | stays minimized | the same |

## The fix

win32u/window.c, window_min_maximize() and set_window_placement(). Only for a window that is minimized. SW_SHOWNOACTIVATE of one that is maximized and **not** minimized makes a normal one and forgets the flag, as before. Wine's own test in msg.c (step 13) wants that. The first version of this patch had it wrong, and that test found it.

Only the state and the placement are corrected. The messages differ from Windows in details, before and after.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | test_restore_maximized() in dlls/user32/tests/win.c, 24 cases. **Passed on Windows 10 and 11, x86_64 and i686,** 239 tests, 0 failures, 2027-01-01 ([results](../../../docs/wine-repro/windows-l1-minimized-2027-01-02/README.md)). Its values are those measured above |
| L2 | here in KWin and Weston: the new test 239 of 239, Wine 11.23 has 50 failures in it. user32 win and msg: no new failure against step34. **X11:** see [the tests of step35](../../../docs/compatibility/review-step34.md#tests-of-step35) |
| L3 | [minimized-commands](../../../docs/wine-repro/win32u-minimized-commands/README.md): state and placement as in Windows in **168 of 168** cases |
| L4 | waits |

## Open

- All drivers get this, also X11. There it is only run by the automatic tests.
- ~~SetWindowPlacement() with SW_SHOWNOACTIVATE and SW_SHOWMAXIMIZED isn't measured.~~ It is now, and SW_SHOWNOACTIVATE is wrong here. [Version 2](../win32u-minimized-commands-v2/README.md) corrects it.

<!-- winum-test: l1 -->
