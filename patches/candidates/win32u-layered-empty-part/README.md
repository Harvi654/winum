# Nothing to draw into a layered window

**In the consolidated build this is a part of [win32u-layered-source-dc-v3](../win32u-layered-source-dc-v3/README.md)**, with the same code.

Status: **trial**, waits for review and for L4. Not in patches/series, not in step16, in step17. On top of [win32u-layered-source-dc-v2](../win32u-layered-source-dc-v2/README.md). Answers R124 of the [review of step16](../../../docs/compatibility/review-step16.md).

In plain words: a program can say which part of a window it wants to draw. If that part lies outside of the window, there is nothing to do. Wine still looked at the source, at a moment when it must not, and the program could hang.

## The problem

Found by Codex in the source, **measured** here on step16. R94 was a circle of two locks: one thread draws a layered window from the DC of another window and has the lock of the surface, another one changes that window and has the user lock. win32u-layered-source-dc makes a copy of the source first, so it isn't touched with the surface locked. It made no copy if the part to draw was empty, and went on with the DC of the window.

`lock-stress.exe empty` hangs on step16 after 5 to 29 rounds, in each of four runs. hang-report.py: `DEADLOCK: 4712 -> 4806 -> 4712`, the user lock against the lock of the surface. Wine 11.23 without our patches doesn't end either.

## The fix

An empty part is recognized before the surface is locked. Nothing is drawn from the source while the surface is locked, and the call returns TRUE. Its DC is still used before that, to convert the coordinates. A new place and size are still taken, as before.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step16 with --fuzz=0, win32u builds here. The build is step17 |
| L1 | [ulw-failed](../../../docs/wine-repro/win32u-ulw-failed/README.md) case 11 on Windows 10 and 11: TRUE, nothing changes. Wine 11.23 and step16 return FALSE, this returns TRUE. Cases 18 to 20, moved, larger, and from the DC of a window, are the same as on Windows too, [2026-12-31](../../../docs/wine-repro/windows-measure-small-2026-12-31/README.md#results) |
| L2 | user32 win and msg: the same number of failures as step16, 15 (KWin) and 21 (Weston), x86_64 |
| L3 | [lock-stress](../../../docs/wine-repro/winewayland-lock-stress/README.md) `empty`: 55102 rounds in Weston (x86_64) and 40056 in KWin (i686) without a hang. `source` as before. ulw-failed: only the results of 11 and 18 to 20 differ from step16 |
| L4 | not run. No CAD program is known to do this |

<!-- winum-test: l3-only: a hang of two threads with the locks of Wine; the result of the call is measured in ulw-failed -->

## Open

Nothing known. Until 2026-12-31: what Windows does in the cases 18 to 20. It is the same.
