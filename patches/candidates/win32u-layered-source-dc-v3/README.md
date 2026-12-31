# Don't draw from a window while a layered window is locked, version 3

Status: **trial**, waits for the review of the whole series. Not in patches/series. In the [consolidated build](../consolidated/README.md).

[Version 2](../win32u-layered-source-dc-v2/README.md) and [win32u-layered-empty-part](../win32u-layered-empty-part/README.md) in one patch, both answer the same question: when may UpdateLayeredWindow() touch its source? Their pages have the problem and how it was found. **The code is the same as with the two,** compared file by file.

In plain words: Wine kept a window locked while it copied a picture into it from another one. The other one could need a lock that somebody else held, who waited for the first. Now the picture is taken before, and if there is nothing to copy, nothing is touched.

## Validation

| Level | |
| --- | --- |
| L0 | the whole consolidated series applies to Wine 11.23 with --fuzz=0 |
| L1 | no Wine test yet. [ulw-failed](../../../docs/wine-repro/win32u-ulw-failed/README.md) on Windows 10 and 11, 64 and 32 bit: a source that can't be used, an empty part, and three cases near it give the same as this |
| L2 | user32 win and msg: the same failures with and without the part for an empty rectangle |
| L3 | [lock-stress](../../../docs/wine-repro/winewayland-lock-stress/README.md) source and empty: no hang. ulw-failed as on Windows for the cases above |
| L4 | as a part of step24, whose code is the same: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer) |

<!-- winum-test: l3-only: a hang of two threads with the locks of Wine; the results of the call are measured on Windows with ulw-failed, the test in user32 has to be written -->

## Open

As on the page of version 2: the last error, a source that is too small or mirrored, and the test in user32.
