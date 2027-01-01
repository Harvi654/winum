# Who is between two new windows of a new desktop

user32 win, line 1791, makes two windows on a new desktop and expects one right below the other. In the [second paired run](../../compatibility/review-step26.md#l2-the-tests-of-wine) another window was between them, in both architectures, with the consolidated series only.

- `new-desktop-order.c` makes the same windows and says whose window is between. It also counts the windows that come in the next 0.4 s.
- `clip-after-mode.c` shows the clip rectangle of the cursor after a change to 640x480, for dxgi, line 7671.
- `run.sh WINE OUT NAME` runs both in KWin's virtual backend, `.github/workflows/test-new-desktop-order.yml` with the released build and step28 in KWin 6.

## Results

Run 53090763392, 2027-01-01, kwin 6.8.4, 1280x1024. Released is winum-11.23-2.

| 30 new desktops in one process, a window between | Released | step28 |
| --- | --- | --- |
| x86_64 | 7 | 11 |
| i686 | 15 | 16 |
| x86_64, with 8 busy loops | 1 | 0 |
| i686, with 8 busy loops | 1 | 0 |

- The window between is always one of explorer.exe: its IME, Shell_TrayWnd, WineAppBar, Message or DDE windows. Nearly all of its windows come after those of the program.
- With one desktop in a fresh process it never happened, 0 of 15 in each of the eight cases. The test of user32 makes its desktop late in a long run. KWin 5.27 here: 0 of 60 with each side.
- **[?]** Why explorer.exe is late: the program waits for it with NtUserWaitForInputIdle(), which may see it idle before its windows are there.
- The clip rectangle after the change to 640x480 is 0,-16 to 640,496 with both builds. That is the whole 1280x1024 in the units of 640x480. The test expects 0,0 to 640,480.

Both are faults of Wine 11.23, not of the series. Nothing was changed for them.

Two runs before, 53090231116 and 53090488361, measured nothing: KWin ended at its start. With its copy named kwin_wayland and a few more packages it starts.
