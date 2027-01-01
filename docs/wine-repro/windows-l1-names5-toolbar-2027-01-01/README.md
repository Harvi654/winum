# Windows: the end of a long cursor name, and where a toolbar begins a new row

Half a minute, no network. Run `run-l1.bat` in the offline VM, Windows 10 and 11, and send `result-l1.txt`. Artifact `l1-names5-toolbar` of "Build Windows measurement package". The protection of Windows stays on.

1. **cursor-names-l1.exe**, the test of [win32u-foreign-cursor-names-v6](../../../patches/candidates/win32u-foreign-cursor-names-v6/README.md), R154. Expected: `122 tests executed`, `0 failures`, `exit 0`.
2. **toolbar-wrap.exe** measures, it has no expected values. The buttons of Wine's own test of the toolbar, in windows with a width of 655 to 710: how wide is the client area, and after which button does a new row begin?
3. **toolbar-test.exe** is that test of Wine 11.23, unchanged. Does it pass on Windows today? Failures are a result here too, so the exit code may be another than 0.
4. **defender.ps1** reads the SHA-256 of the programs and what Defender has reported in the last hour: the name, the file and the action. It changes nothing, and replaces the names of the user and of the computer. It may not be allowed to read the log without an administrator, then it says so.

The last line is `END`.

## Results

**Windows 10 (19045.6466) and Windows 11 (26300.10251), 2027-01-01.** [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt). Both are the same, x86_64 and i686 too.

- **cursor-names-l1: 122 tests, 0 failures, exit 0,** four times. R154 is done.
- **toolbar-test: 2199 tests, 0 failures, exit 0,** four times. So Wine's test describes Windows of today.
- **toolbar-wrap:** the window of 680 has a client area of **664,** the width that win32u-padded-border-v2 gives it, and **button 31 is in the second row, from 644 to 667,** 3 points beyond the end. It goes to the third row only below 651, that is with a window narrower than 667. So the difference is in Wine's toolbar, and the thin frame had hidden it. Why is [measured further](../comctl32-toolbar-wrap-width/README.md): the window of the parent seems to count, not the client area.
- Defender has reported nothing in the hour before.

## Why the toolbar

comctl32 toolbar, lines 1550 and 1552, is the one new failure of the [paired tests](../../compatibility/review-step26.md#l2-the-tests-of-wine) that isn't explained. What toolbar-wrap.exe returns in KWin 5.27, x86_64:

| A window of 680 | Client area | Button 31 |
| --- | --- | --- |
| Wine 11.23 | 672 | 644 to 667, in the second row |
| with win32u-padded-border-v2 | 664 | would end at 667, so it begins the third row |

In both, the row breaks as soon as the client area is narrower than 667. So nothing in the toolbar has changed, only the width, and that is the one of Windows 10 and 11. The test expects button 31 in the second row. **[?]** Either Windows puts it there with 664 too, then Wine's toolbar has a fault that the thin frame had hidden, or the test fails on a Windows with this frame as well.

Wine, 2027-01-01, Weston, the series of step28, x86_64 and i686: 122 tests, 1 todo, 0 failures. toolbar-test has the same 9 failures as in the paired tests.
