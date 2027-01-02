# A window that is maximized while it is minimized comes back small, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step36, in place of [version 1](../winewayland-restored-config/README.md), which stays as it is in step35, not in patches/series. Needs [winewayland-minimized-stays-v2](../winewayland-minimized-stays-v2/README.md).

The problem is described with version 1. **Version 1 brought a new one,** found while R185 of the [review of step35](../../../docs/compatibility/review-step35.md) was looked at.

In plain words: a program is brought back from the task bar and shows a question at once, such as "the file has changed, load it again?". Until somebody answers, its main window doesn't take any change from Linux. It isn't maximized, and perhaps not even drawn.

## The problem of version 1

1. The driver restores the window with SC_RESTORE, and puts the config aside until the program has handled that.
2. The program shows a dialog in there. So SC_RESTORE doesn't return until the dialog is closed.
3. A new config takes the place of the one put aside. But as one is there already, no new message tells the window. Nothing is acknowledged, and the window has the old size.

**Measured,** [case 14](../../../docs/wine-repro/winewayland-config-order/README.md): 500 wide in place of 1296 while the dialog is there. step34 is right here, and Wine 11.23 takes the size of the config too. That a window isn't drawn meanwhile wasn't looked at **[?]**.

## The fix

The message for the config is posted before SC_RESTORE. Any message loop of the program handles it, also the one of a dialog. Nothing is handled after SC_RESTORE any more, so a program that refuses to be restored isn't asked again from there.

If the program looks at its messages in there and a new config with "activated" comes, it is asked again inside. That is one call for each config, as in step34 and Wine 11.23, and it is as deep as the program itself makes it. Five such configs: six calls, and it stays minimized.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | the program isn't told by the compositor there, nothing to measure |
| L2 | [with the other changes of step36](../../../docs/compatibility/review-step35.md#tests-of-step36) |
| L3 | cases 5, 6, 12, 13 and 14 of [config-order](../../../docs/wine-repro/winewayland-config-order/README.md) right. Version 1 fails in 14, step34 in 5, 6, 12 and 13 |
| L4 | waits |

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
