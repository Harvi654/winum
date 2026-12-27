# Windows: the frame, the taskbar and the composition

For [the strip and the edges](../winewayland-window-edges/README.md). Built by `measure-windows.yml` at 018b825, run 52162003062, as the artifact `windows-measure-frame`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM. The taskbar as it is after the installation, 100%.
2. Run `run-measure.bat`. About half a minute, windows appear and disappear.
3. Send back `result.txt`. It has the version of Windows and numbers.

[frame-state.c](../winewayland-window-edges/frame-state.c), four times: made for Windows XP (`frame5`) and for Windows 7 and later (`frame6`), as the answers about the frame can depend on it, each in 64 and 32 bits.

Nothing is expected beforehand. 

## Results, 2026-12-27

[Windows 10](result-windows10.txt) 19045 at 1920x1080, [Windows 11](result-windows11.txt) 26300 at 1280x800. x86_64 and i686 are the same. [What it means](../winewayland-window-edges/README.md).
The two differ only in what depends on the size of the screen, and in DWMWA_EXTENDED_FRAME_BOUNDS of a maximized window: for the window that is all client area 0, 0, 0, 0 on Windows 10 and 8, 8, 8, 0 on Windows 11, with the extended frame 8, 8, 8, 8 and 8, 8, 8, 0.
