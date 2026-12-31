# Does a window end in the state that its program asked for last?

[state-changes.c](state-changes.c) maximizes, minimizes, restores, hides and shows windows, and makes them fill the screen, in 15 ways. The steps come without a pause, or with one. 0.9 s after the last one it compares the state and the size with what was asked last. [state-changes.py](state-changes.py) lists what the window asks the compositor for, and how many configs come back.

    x86_64-w64-mingw32-gcc -O2 -Wall -o state-changes.exe state-changes.c -lgdi32
    WAYLAND_DEBUG=1 wine state-changes.exe 300 2> LOG; ./state-changes.py LOG
    state-changes.exe 300 4 4 9                                                one case, nine times

## Results, 2026-12-31

x86_64, no panel. The cases that are **wrong**, of 15:

| Pause | | Wine 11.23 | step24 | the consolidated series |
| --- | --- | --- | --- | --- |
| 300 ms | KWin 5.27.11 | 2, 7, 14 | 2, **4**, 14 | 1, 2, 7 |
| | Weston 13 | 7 | 7 | 7 |
| | labwc 0.7.1 | 1, 2, 7 | not run | 1, 2, 7 |
| none | KWin | 4, others not run | 2, 4 | 2, 4, 5 |
| | Weston | 2, 5, and 4 in 3 of 16 | 2, 5, and 4 in 8 of 16 | 2, 4, 5, 14, one run |
| | labwc | not run | not run | 2, 5 |

- **Case 4,** maximized and then normal: a fault of step24 in KWin, corrected by [winewayland-maximized-size-limits](../../../patches/candidates/winewayland-maximized-size-limits/README.md). **Case 14** is the same without a sizing border, and Wine 11.23 has it too.
- **The state is asked for twice** with [winewayland-initial-state-v2](../../../patches/candidates/winewayland-initial-state-v2/README.md). A maximized window has 2 configs with and without the patch in KWin and Weston. A fullscreen one can get the same config twice in KWin, where one of a normal window came before.
- Hidden and shown again, with another owner or not, maximized or a layered window of the size of the screen: right in all three.

## Open

**A maximized window that its program minimizes comes back, as far as the program knows** (case 2, and 1 and 7 because of it). KWin and labwc answer with a config when the window loses the keyboard. The driver takes the first config after a minimize for the request to restore the window, and sends it SC_RESTORE. The compositor still shows it minimized. In the log: `set_minimized`, `configure(1280, 800, ...)`, "restoring from minimize". **Wine 11.23 has the same.** The protocol has no state "minimized", so the config has to be read more closely, whether the window is activated for example **[?]**. No patch yet.

**Steps without a pause** (2, 4, 5, 14): the program changes the state before the first config has come, and the window follows the config. Wine 11.23 has the same. No program was seen to do it.

On Windows it wasn't run. What is right is what the documentation of ShowWindow() says, and that isn't a measurement.
