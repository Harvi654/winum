# Second reading of the six AutoCAD patches of step 1

[Guide](README.md) · [One build from both sides](consolidation.md) · [Baseline](baseline.md)

Codex wrote A04, A15, A16, A20, A21 and A22. Claude read them in full on 2026-12-27, as the rules ask for before a patch can go into a normal build. They were taken unchanged. **Not approved for patches/series**: that needs what is in the last column.

They apply to pr14-core-8 with zero fuzz and touch no file of the graphics. "Measured" is the container, x86_64 and i686, the same build with and without the six.

| Patch | Read | Measured | Before patches/series |
| --- | --- | --- | --- |
| A04 [palette](../../patches/candidates/win32u-palette-broadcast/README.md) | right and small. Asks the screen once per activation, the DC is given back before the program is called. If it can't ask, all is as before | its test: 2 failures without it, none with it | L2 of user32 with the new test |
| A15 [Delete makes no character](../../patches/candidates/winewayland-delete-translation/README.md) | right. Only VK_DELETE and only 0x7f, so Ctrl+Backspace stays. Numpad Delete too, as measured on Windows | character 007f gone for both keys, nine control keys the same | is it needed next to A16? step1-a16 |
| A16 [Delete goes to the program](../../patches/candidates/imm32-direct-delete/README.md) | does what it says. **The cause is more general**: every key except the modifiers makes the same detour through the input method | not in the container: it needs a key from the compositor | measure on Windows what a key does with an input method that has no composition; then the general form or the reason against it |
| A20 [empty fallback font](../../patches/candidates/gdi32-empty-fallback/README.md) | right. Remembers only "this script has no font" and only in one call. The glyphs are still checked each time | time of an EDIT with 500 control characters 17 to 5.7 ms, with mixed ones 67 to 5.3 ms, the same lines | its page says that the Windows measurement is pending. It changes only the time, so the same result with and without it is what counts |
| A21 [forced line break](../../patches/candidates/comctl32-edit-forced-wrap/README.md) | right: the old code used the index of the last character as a number of characters. A pair that is one sign is not cut; if not even one fits it is taken whole, so the loop ends | 22, 23, 23 characters become **23, 24, 24**, as on Windows 10 and 11 | the EDIT of user32 (programs without a manifest) has the same old code. Measure `boundary.c` without the manifest too |
| A22 [width of EDIT](../../patches/candidates/comctl32-edit-rect/README.md) | right for its case. **The case is narrow**: no border, only the right side changes. The function has five conditions, and for all else the old way stays, which takes the margins off twice | the asked width is kept in all 12 rows, before it was 185 for 191, or 994 | measure on Windows with a border, with another left side, top and height. If Windows always keeps what was asked for, the conditions go away |

`boundary.c` and `metrics.c` need a manifest for version 6 of the common controls, or they test the EDIT of user32 and show no difference. That happened in the first run here.
