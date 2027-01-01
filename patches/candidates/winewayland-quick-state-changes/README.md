# Two changes of the state at once, and the second is lost

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step34, not in patches/series.

In plain words: a program makes its window large and at once small again. Linux was asked only for the first, so the window stayed large.

## The problem

Step 15 and 16 of [window-states](../../../docs/wine-repro/winewayland-window-states/README.md). In Wine 11.23 and step33 the window ends in the wrong state, in KWin 5.27.11, labwc 0.7.1 and Weston 13, and **in the maintainer's Plasma with KWin 6.8.4**. On Windows 10 and 11 the last change counts.

The driver compares the state that the program wants with the one of the last config. After the first request that is still the old one. The second change goes back to it, so nothing seems to differ and nothing is asked. Then the answer to the first request comes.

## The fix

- The driver remembers what it has asked for, and compares with that too.
- **An old answer must not count, a refusal must.** Both look the same: another state than the one that was asked for. What tells them apart is the order. Before each request the driver sends a wl_display.sync. A config that arrives before its callback can't be the answer, nor one that had arrived and was waiting for the window. Such a config is left alone if it has another state. The protocol promises a config for the request itself.

Nothing is asked less than before. It waits for nothing and has no time limits.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning, also without the two patches after it |
| L1 | [Windows 10 and 11](../../../docs/wine-repro/windows-measure-windows-2027-01-02/README.md#results-of-the-second-version): what is expected comes from there |
| L2 | with the two patches after it. user32 win (KWin), msg (KWin, Weston): no new failure. In msg the KWin run had 49 failures, step32 59 |
| Other tests in KWin | dialogs 12 of 13, and the other one can't be judged in KWin, as before. Moving and sizing windows, splitters, the limits of the mouse (24 of 24): all right. Places of menus: the same as with step33. window-states as i686 in KWin and labwc: 38 of 38 |
| L3 | steps 15 and 16 right in KWin, labwc and Weston, with the WM_SIZE messages of Windows. **quick**, 60 times two to five random changes: see below |
| L4 | [2027-01-01, Inventor 2027 with DirectX 12 and 11, AutoCAD 2027](../../../docs/compatibility/review-step31.md#l4-of-step34): windows minimized and brought back with the task bar, all right |

| `window-states.exe quick`, wrong at the end | step33 | with the three patches |
| --- | --- | --- |
| **Windows 10 and 11** | | **0, 0** |
| KWin | 11 wrong states, 15 wrong sizes | **0, 0** |
| Weston | 13 and 11, with an older version of the test | **0, 0** |
| labwc | Wine 11.23: 6 and 3 | 6, 0 |

The six in labwc are all the same: it doesn't maximize a window that is minimized, and answers with a normal one. That is a refusal, and it is taken.

The first version of this patch had a hole that "quick" has found: a config that had arrived but wasn't handled yet wasn't taken for an old one.

## Open

- sway refuses the maximized state at all, and keeps the wrong size then. That is [another question](../../../docs/compatibility/window-state-machine.md#what-isnt-right-and-why).
- **Hyprland isn't tested.** It sends the maximized state for tiled windows too. The state is remembered after winewayland-maximized-work-area has cleared that, so the driver shouldn't ask to unset it (source).
- If the user changes the state in the compositor in the same moment as the program, one of the two wins. Which one isn't measured.

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
