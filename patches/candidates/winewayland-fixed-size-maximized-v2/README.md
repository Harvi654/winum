# A window of a fixed size can't be maximized, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step35, in place of [version 1](../winewayland-fixed-size-maximized/README.md), which stays as it is in step34, not in patches/series. Needs [winewayland-quick-state-changes-v2](../winewayland-quick-state-changes-v2/README.md).

The problem and the fix are described with version 1: the limits of the size are taken back with one commit more, before the window is maximized.

## What is different

**R177 of the [review of step34](../../../docs/compatibility/review-step34.md).** In version 1 the commit came after the mark that tells old configs from new ones. A compositor may send a config for that commit. It wasn't an old one then, so it was taken for the answer.

**Measured** with [config-order](../../../docs/wine-repro/winewayland-config-order/README.md), case 9: a compositor that answers the commit at once and the request 200 ms later. The window was maximized, normal and maximized again. Now the commit comes first, and the window is maximized once.

If the compositor sends that config later, between the request and the answer (case 10), nothing tells it from an answer. The window may be normal for a moment, and is right in the end.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | as version 1 |
| L2 | [all seven changes of step35 together](../../../docs/compatibility/review-step34.md#tests-of-step35) |
| L3 | cases 9 and 10, steps 20 and 21 of [window-states](../../../docs/wine-repro/winewayland-window-states/README.md) |
| L4 | waits |

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
