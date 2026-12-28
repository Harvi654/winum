# The frame of a window has its padding, and it is set as on Windows

Status: **trial**, L1 passed, waits for review and for L4. Not in patches/series. In step7, in the place of [the first one](../win32u-padded-border/README.md), which has the reasons and what else it changes. Frozen as reviewed there.

In plain words: a window edge has two parts, a border and a padding. Some programs tell Windows only one number. Windows takes that for both together. Wine either forgot the padding or kept too much of it, and that is for all programs, not only the one that asked.

## New since the review (R81)

| A program sets | step6 | with this, and [Windows 11](../../../docs/wine-repro/windows-measure-short-2026-12-28/README.md) |
| --- | --- | --- |
| short size, ANSI, 2 from 5/7 | 2/0 | 1/1 |
| short size, Unicode, 2 from 5/7 | 2/7 | 1/1 |
| full size, a program for 5.2, 5/0 from 1/4 | 1/4 | 5/0 |

user32 passes the short size on instead of filling in a padding of 0, and win32u divides the number.

## Validation

| Level | |
| --- | --- |
| L0 | the changed DLLs build here. The whole build is step7 |
| L1 | a test in user32/tests/sysparams.c, 525 checks. Its numbers were measured on Windows 11. [Built for 5.2 and 6.0](../../../docs/wine-repro/windows-measure-short-2026-12-28/build-l1.sh), **passed on Windows 10 and 11**, 2026-12-28, x86_64 and i686, [results](../../../docs/wine-repro/windows-measure-short-2026-12-28/README.md#the-test-of-the-patch-on-windows-2026-12-28) |
| L2 | user32/tests/sysparams.c for 5.2 and 6.0: the same lines as step6. win.c doesn't come to its end here, with or without the patch |
| L3 | the test: step6 156 (5.2) and 29 (6.0) failures, **with this 0**, x86_64 and i686. short.c: all 1344 numbers of part 2 as on Windows 11. edge-drag 8 of 8, drag-release 4 of 4 |
| L4 | 2026-12-28, step7: Inventor 2027 twice and AutoCAD 2027, no problem with the frame reported, without BorderWidth set by hand. The graphics driver of the Inventor runs wasn't written down |

Three lines of sysparams.c about a message rectangle come and go by themselves, in step6 (3 of 4 runs) and with this (3 of 4). They have nothing to do with it.

## Open

- SPI_SETBORDER with another border reads the other numbers from the registry again on Windows. Not here. No program is known that needs it.
- A caption without a sizing frame has 8 instead of 3 on Windows, for new programs. A patch of its own later.
- The six lines of the test that want other numbers than Windows gives: [one by one](../../../docs/compatibility/review-step5.md#r90-one-by-one).
