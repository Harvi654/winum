# Windows: NONCLIENTMETRICS without the padding, and the sizes that follow

For [win32u-padded-border](../../../patches/candidates/win32u-padded-border/README.md), Codex's twelfth review, R81 and R90. Built by `measure-windows.yml` as the artifact `windows-measure-metrics`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM.
2. Run `run-measure.bat` and don't touch the mouse. About two minutes.
3. Send back `result.txt`. It has the version of Windows and numbers.
4. Go back to the snapshot. The program sets its numbers back itself, this is only to be sure.

Nothing is expected beforehand. What Windows prints is what is right.

## The questions

- NONCLIENTMETRICS has a short size, without iPaddedBorderWidth, for old programs. If one of them sets another number, **does the padding stay?** Unicode and ANSI, short and full, for subsystem 5.2 and 6.0. Each build asks the other one what it sees.
- SM_CXMIN, SM_CYMIN and the others of the six failures of user32/tests/sysparams.c, with six pairs of border and padding, at 96, 120, 144 and 192 DPI.
- The frame of a dialog with a caption and without a sizing frame: AdjustWindowRectEx(), the same for DPI, and a real window.
- dialog-owner.exe: the five new cases, where the windows between the dialog and the main window change.

## Here, build step6, x86_64

In the ANSI form with the short size **the padding is set to 0**: SM_CXPADDEDBORDER 4 before, 0 after, and for the other build too. With the other three it stays. user32 fills in 0 and gives the full size to win32u, so win32u can't know. The six pairs work.

## What Windows says, 2026-12-28

Windows 10 (19045) and 11 (26300), x86_64 and i686. [10](result-windows10.txt), [11](result-windows11.txt). They differ only in the size of the screen. border/padding as they really are; "old" is subsystem 5.2, "new" 6.0.

**A fault of this program.** Its first build is an old one. Such a program is told 5/0 where 1/4 is meant, and it put 5/0 back at the end. "everything is set back" was wrong, and the three builds after it began with 5/0. So part 3 says nothing about the usual 1/4, except for the very first case. Parts 4 and 6 set their own start and are good. [A second package](../windows-measure-short-2026-12-28/README.md) starts each case by itself.

| | Windows | Wine, step6 |
| --- | --- | --- |
| GET, short size | the padding isn't written, all four builds | the same |
| SET, full size, old program | **both numbers as they are.** It reads 5/0 for 1/4, so reading and setting again leaves 5/0 | the padding stays 4 and is taken from the border: 1/4 |
| SET, full size, new program | both numbers as they are | the same |
| SET, short size, border 2, from 5/7 | **1/1**, Unicode and ANSI, old and new | Unicode 2/7, ANSI 2/0 |
| SET, short size, border 5, from 5/0 | 5/0 | the same |
| SystemParametersInfoForDpi(), old program | the real 1/4 | the same |
| the same, short size | refused, error 0x57 | not compared |
| SPI_SETBORDER 1 and 3, from a session 5/0 | 1/4 and 3/4. 5 leaves 5/0. The rest [comes from the registry](../windows-measure-short-2026-12-28/README.md) | the padding of the session stays |

So in the short size Windows takes the number for **border and padding together**, and ANSI is no different from Unicode.

**The sizes.** In 28 tables SM_CYMIN is SM_CYCAPTION and two frames. SM_CXMIN is 3 caption buttons, one caption height, two frames, 4 and a rest that depends on DPI only (28, 29, 40, 52), which would be 4 letters of the caption font. That is Wine's rule. The numbers in it differ: a caption button is 36 wide there and 18 here, the caption 22 high and 25 here.
SM_CXMIN is 136 as long as nothing was set, and 178 after a SET that didn't touch it. The button isn't the reason, [it is 36 both times](../windows-measure-short-2026-12-28/README.md) **[?]**.

**Frame of a window with a caption and no sizing frame**, new programs: with a padding it is **the same as a sizing frame** (8 for 1/4, 14 for 1/10, 10 for 3/4), without one it is 3. Old programs always have 3. AdjustWindowRectEx() at all four DPI; a real window only without padding. Wine has 3.

**dialog-owner:** 13 cases, both architectures, both versions: the dialog stays above its main window in all but "no owner". step6 is the same.
