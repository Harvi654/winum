# Two monitors at the same place, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step35, in place of [version 1](../win32u-one-mode-position/README.md), which stays as it is in step33 and step34, not in patches/series.

The problem is described with version 1.

## What is different

**R181 of the [review of step34](../../../docs/compatibility/review-step34.md).** The position was copied also if the current mode has none. Now it is copied only if DM_POSITION is set.

The callers were read: winewayland always gives a position. The two in win32u, for the null driver and the virtual desktop, give one or have zero there. So nothing changes today, it is for a caller that comes later.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | not run by the maintainer, see L2 of version 1 |
| L2 | [all seven changes of step35 together](../../../docs/compatibility/review-step34.md#tests-of-step35) |
| L3 | two monitors in KWin: [window-states](../../../docs/wine-repro/winewayland-window-states/README.md) right, with the second monitor at 640,0 |
| L4 | waits |

<!-- winum-test: l3-only: needs two monitors whose host tells one mode only, which isn't so on Windows; Wine's sysparams test covers the field -->
