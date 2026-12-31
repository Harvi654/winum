# Nothing to draw into a layered window

Status: **trial**, waits for review and for L4. Not in patches/series, not in step16, in step17. On top of [win32u-layered-source-dc-v2](../win32u-layered-source-dc-v2/README.md). Answers R124 of the [review of step16](../../../docs/compatibility/review-step16.md).

In plain words: a program can say which part of a window it wants to draw. If that part lies outside of the window, there is nothing to do. Wine still looked at the source, at a moment when it must not, and the program could hang.

## The problem

Found by Codex in the source, **measured** here on step16. R94 was a circle of two locks: one thread draws a layered window from the DC of another window and has the lock of the surface, another one changes that window and has the user lock. win32u-layered-source-dc makes a copy of the source first, so it isn't touched with the surface locked. It made no copy if the part to draw was empty, and went on with the DC of the window.

`lock-stress.exe empty` hangs on step16 after 5 to 29 rounds, in each of four runs. hang-report.py: `DEADLOCK: 4712 -> 4806 -> 4712`, the user lock against the lock of the surface. Wine 11.23 without our patches doesn't end either.

## The fix

An empty part is recognized before the surface is locked. The source isn't looked at anymore, and the call returns TRUE. A new place and size are still taken, as before.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step16 with --fuzz=0, win32u builds here. The build is step17 |
| L1 | [ulw-failed](../../../docs/wine-repro/win32u-ulw-failed/README.md) case 11 on Windows 10 and 11: TRUE, nothing changes. Wine 11.23 and step16 return FALSE, this returns TRUE. Cases 18 to 20 are new and weren't run on Windows |
| L2 | user32 win and msg: the same number of failures as step16, 15 (KWin) and 21 (Weston), x86_64 |
| L3 | [lock-stress](../../../docs/wine-repro/winewayland-lock-stress/README.md) `empty`: 55102 rounds in Weston (x86_64) and 40056 in KWin (i686) without a hang. `source` as before. ulw-failed: only the results of 11 and 18 to 20 differ from step16 |
| L4 | not run. No CAD program is known to do this |

<!-- winum-test: l3-only: a hang of two threads with the locks of Wine; the result of the call is measured in ulw-failed -->

## Open

- What Windows does with a new place or size and nothing to draw, cases 18 and 19.
