# A window that its program minimizes comes back at once, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step35, in place of [version 1](../winewayland-minimized-stays/README.md), which stays as it is in step34, not in patches/series. Needs [winewayland-quick-state-changes-v2](../winewayland-quick-state-changes-v2/README.md).

The problem and the fix are described with version 1: only a config with "activated" from after the request brings the window back.

## What is different

**R176 of the [review of step34](../../../docs/compatibility/review-step34.md).** Version 1 used one mark for two questions: "is this config older than the last request for another state?" and "is it older than the minimizing?". After a request for maximized a config has to follow, after set_minimized none has to. So a config that was waiting when the window was minimized was dropped for good, with the state in it.

**Measured** with [config-order](../../../docs/wine-repro/winewayland-config-order/README.md), case 6: the compositor makes the window fullscreen, and the program minimizes it before it has seen that. Version 1 never acknowledged that config. Now it is acknowledged, its state counts, and the window stays minimized.

These are two marks now.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | as version 1 |
| L2 | [all seven changes of step35 together](../../../docs/compatibility/review-step34.md#tests-of-step35) |
| L3 | case 6 and 7 of [config-order](../../../docs/wine-repro/winewayland-config-order/README.md), KWin with a task bar made by a script and labwc with Alt+Tab: 9 of 9 steps |
| L4 | waits |

## Open

As with version 1. Its first point, SW_SHOWNORMAL, is corrected by [win32u-minimized-commands](../win32u-minimized-commands/README.md).

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
