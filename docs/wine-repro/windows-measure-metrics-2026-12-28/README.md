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
