# A window that is maximized while it is minimized comes back small

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step35, not in patches/series. Needs [winewayland-minimized-stays-v2](../winewayland-minimized-stays-v2/README.md).

In plain words: a window is in the task bar. The user maximizes it from there, or makes it fullscreen. It comes back, Linux has it in the full size, and the program has still the small one.

## The problem

Found 2027-01-01 with [config-order](../../../docs/wine-repro/winewayland-config-order/README.md), cases 5 and 6, in step34. In Wine 11.23 case 5 is wrong too; case 6 is right there, as it doesn't keep the window minimized in the first place.

The config that brings a window back was acknowledged and not looked at any further, because another one was expected to follow. None has to. Seen in KWin 5.27 with a script that does both at once: for "fullscreen" the compositor had F 1280x800, the program a window of 500x400.

## The fix

The window is restored, and then the config is handled as for any other window. If the program doesn't let its window be restored, the config is only acknowledged, as before.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | the program isn't told by the compositor there, nothing to measure |
| L2 | [all seven changes of step35 together](../../../docs/compatibility/review-step34.md#tests-of-step35) |
| L3 | all 17 steps of [config-order](../../../docs/wine-repro/winewayland-config-order/README.md) right. KWin 5.27 with a script: maximized, and the window is maximized in both places; fullscreen, and it has 1280x800 |
| L4 | waits |

## Open

In KWin with the script, a window that is maximized for its program **and** then made fullscreen by the compositor while it is minimized gets a wrong size, 160x31 or 500x400. It was so before this patch. Maximized and fullscreen at once is a case of its own, no user has reported it, not looked at **[?]**.

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
