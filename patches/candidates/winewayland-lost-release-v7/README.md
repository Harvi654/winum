# A button whose window was closed by the press, version 7

Status: **replaced** by [version 8](../winewayland-lost-release-v8/README.md) in step32, stays as it is in step31. It took the place of [version 6](../winewayland-lost-release-v6/README.md), which stays as it is in step27 to step30. Not in patches/series. The problem is described with [version 1](../winewayland-lost-release/README.md), how it works with versions 5 and 6.

In plain words: the programs agree on who writes down what the mouse does by means of a shared lock. If a program couldn't get that lock made once, it never asked again, and worked without it until it ended.

## What was wrong with version 6

R162 of the [review of step30](../../../docs/compatibility/review-step30.md). The mutex was created in a pthread_once(), so one refusal of the server counted for the whole life of the process.

**Reproduced in the model,** [sequences](../../../docs/wine-repro/winewayland-release-lost/README.md#the-mutex-is-refused-once-2027-01-01): the first try is refused and a process may stand still. 3 623 of 20 000 orders were wrong, now 0. Never seen with real windows.

## The fix

The mutex is created by the first event that needs it, and the next one tries again if that failed. Two threads may do it at the same time, then one of the two handles is closed. Nothing else is changed.

## What is still not right

- **One release too many is possible** in two rare cases, both the same as in version 6: the server has no memory for the mark of a press **and** a process stands still for a whole click (176 of 20 000 orders with both, in the model of KWin; 304 in one of labwc), or a process is stopped while it has the mutex (1 of 4 clicks in hold-pointer). What a program gets is a second "button up", or one that lets the next press go too early. **Accepted by the maintainer on 2027-01-01,** because the other way is that the mouse waits for a process that doesn't go on. It is another deviation than the one accepted on 2026-12-31, the button that is let go too early in labwc.
- **Pressed twice without a release between (R161).** If the server refuses a release and refuses it again at the next press, that press is sent, and the programs see down, down, up. In the model with one event of four refused: 644 of 20 000 orders, each after a refused release and none without. Left as it is: without the second "down" two clicks become one long drag, and Wine 11.23 sends the same (source).
- The rest of [version 6](../winewayland-lost-release-v6/README.md#what-is-still-not-right).

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, the driver builds here without a warning. The full build, both architectures: step31, run 53175614511 |
| L1 | nothing to measure: on Windows the release always comes |
| L2 | the driver has no tests |
| L3 | **sequences:** 65 kinds of 20 000 orders, 0 wrong, 10 of them with the refused mutex; kwin and labwc-told with `stall,props` as in version 6. **Real windows** with the whole of step31, KWin: edge-drag 8 of 8 (x86_64), on-screen 9 of 9 and drag-release 4 of 4 (i686), splitter 8 of 8 (x86_64) |
| L4 | [step31](../../../docs/compatibility/review-step30.md#l4-of-step31), 2027-01-01, the maintainer: Inventor 2027 with DirectX 12 and 11 and AutoCAD 2027 all right. The fault itself was never seen in a program |

<!-- winum-test: l3-only: Windows always tells the release; the compositor that doesn't has no counterpart there -->
