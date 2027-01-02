# A window that is maximized while it is minimized comes back small, version 3

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step38, in place of [version 2](../winewayland-restored-config-v2/README.md), which stays as it is in step36 and step37, not in patches/series. Needs [winewayland-minimized-stays-v2](../winewayland-minimized-stays-v2/README.md) and [winewayland-config-post-failed](../winewayland-config-post-failed/README.md).

The problem is described with [version 1](../winewayland-restored-config/README.md).

## What is different

**R189 of the [review of step37](../../../docs/compatibility/review-step37.md),** a hypothesis there. **It is right, measured, and it was new since step36.** A program may look at its messages before it lets its window be restored: in WM_QUERYOPEN, or if it asks a question before it hands WM_SYSCOMMAND on. Version 2 had the message for the config in the queue by then. It was handled while the window was still minimized, and there it is only acknowledged. So the window came back small, and the compositor had a maximized one. step35 is right here, and had the fault with the dialog after it.

Now the config waits while SC_RESTORE runs and the window is still minimized. As soon as the window is back, or SC_RESTORE has returned, it is told again. So both kinds of dialogs work, also one after the other.

If another config comes meanwhile it takes the place of the first one, and the program is asked again after it has answered. Before, it was asked again **inside** the first question. Five such configs are still six calls, but none is inside another.

**A second fault, older, found with the test for the first one.** The compositor maximizes a window that stays minimized, as with the menu of a task bar, and later the user brings it back. The restored window saw that the compositor had a maximized one and asked it to take that back. Wrong in Wine 11.23 and in all steps. Now the driver remembers which state was there when the window was minimized, and only takes that one back. A program that forgets on purpose that its window was maximized still gets a normal one, as on Windows (case 20).

## What stays

While the program shows a question in WM_QUERYOPEN, nothing that the user does with the window in Linux has an effect until it is answered.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | the program isn't told by the compositor there, nothing to measure |
| L2 | [with the other changes of step38](../../../docs/compatibility/review-step37.md#tests-of-step38) |
| L3 | [config-order](../../../docs/wine-repro/winewayland-config-order/README.md): 37 checks right, also with a pause of 20 and 100 ms and with another event. Version 2 has 6 wrong, in cases 15 to 19 |
| L4 | waits |

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
