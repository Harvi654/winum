# A window that is maximized while it is minimized comes back small, version 4

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step39, in place of [version 3](../winewayland-restored-config-v3/README.md), which stays as it is in step38, not in patches/series. Needs [winewayland-minimized-stays-v2](../winewayland-minimized-stays-v2/README.md) and [winewayland-config-post-failed-v2](../winewayland-config-post-failed-v2/README.md).

The problem is described with [version 1](../winewayland-restored-config/README.md).

## What is different

One line. Version 3 remembers which state the window had when it was minimized, and takes only that one back. For the compositor a window that was hidden is a new one when it is shown again, but the old state was kept. So if a minimized window that had been maximized was hidden and shown, and its program had forgotten that it was maximized, what the user did in the compositor after that was taken back. Now the state is forgotten with the old toplevel.

**Measured,** case 23 of [config-order](../../../docs/wine-repro/winewayland-config-order/README.md), found while the test for R194 was written. It needs four things one after the other, and no program is known that does it.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | the program isn't told by the compositor there, nothing to measure |
| L2 | [with the other changes of step39](../../../docs/compatibility/review-step38.md#tests-of-step39) |
| L3 | config-order: 45 checks right. Version 3 has one wrong, case 23 |
| L4 | waits |

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
