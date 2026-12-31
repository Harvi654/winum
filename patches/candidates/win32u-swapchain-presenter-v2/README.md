# A thread for the pictures of other programs, version 2

Status: **trial**, waits for the review of the whole series. Not in patches/series. In the [consolidated build](../consolidated/README.md).

In plain words: a program can draw into the window of another one, as WebView2 does in Inventor. The owner of the window has to pass the picture on. Its main thread did that, and while it was busy no picture came. Now a thread of its own does it.

**The idea is from @krokosik,** win32u-swapchain-presenter-thread in [pull request 14](https://github.com/Harvi654/winum/pull/14). The code was written again, after tests in which programs were ended in the middle. The header says so now. The code is the same as in [win32u-presenter-on-pr14](../pr14-with-core/README.md), which named the pull request only. The patches that follow it in the series correct single cases, each has its page.

## Validation

| Level | |
| --- | --- |
| L0 | the whole consolidated series applies to Wine 11.23 with --fuzz=0 |
| L3 | together with the patches of the core: cycles 22 of 22 ends of a program, [review of it](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v12.md) |
| L4 | as a part of step24, whose code is the same: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). All pictures came back: 1148, 187 and 617 |

<!-- winum-test: l3-only: how one process shows the pictures of another in Wine has no counterpart on Windows -->
