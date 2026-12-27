# Windows: the frame, the taskbar and the composition

For [the strip and the edges](../winewayland-window-edges/README.md). Built by `measure-windows.yml` at 018b825, run 52162003062, as the artifact `windows-measure-frame`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM. The taskbar as it is after the installation, 100%.
2. Run `run-measure.bat`. About half a minute, windows appear and disappear.
3. Send back `result.txt`. It has the version of Windows and numbers.

[frame-state.c](../winewayland-window-edges/frame-state.c), four times: made for Windows XP (`frame5`) and for Windows 7 and later (`frame6`), as the answers about the frame can depend on it, each in 64 and 32 bits.

Nothing is expected beforehand. **Not run yet.**
