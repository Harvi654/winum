# An image that failed doesn't hide another one, version 2

Status: **trial**, waits for review. Not in patches/series. In step16. Replaces [win32u-failed-present](../win32u-failed-present/README.md), answers R115. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: a program can show the images of two windows with one call. If one of them failed, the other one wasn't shown either.

## The problem

Found by Codex in the source, **measured** here on step15 with two swapchains in one vkQueuePresentKHR(). If the program doesn't ask for the result of each one, Wine only knew the result of the whole call. 3 of 16 cases: the good image wasn't on the screen. step10, before version 1, had all 16 right, so version 1 brought it.

## The fix

Wine always asks the host for the results, in an array of its own, and gives them to the program if it wants them. What the host left out has the result of the whole call. The driver is told once for each surface, as before.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | the tests of Wine weren't run |
| L3 | [present-two](../../../docs/wine-repro/winewayland-present-race/README.md): step15 13 of 16, step16 16 of 16, x86_64 and i686. KWin 5.27.11, lavapipe |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |

<!-- winum-test: l3-only: what a compositor shows of a swapchain has no counterpart on Windows -->

## Open

- An application with more than 16 swapchains in one call takes the memory from the heap. Not run.
- Not run: real graphics cards, DXVK with two swapchains in one call.
