# Windows: the button while a window is dragged, and after

For [drag-release](../winewayland-drag-release/README.md). Built by `measure-windows.yml` as the artifact `windows-measure-drag`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM.
2. Run `run-measure.bat` and don't touch the mouse. Less than one minute, a blue window is dragged.
3. Send back `result.txt`. It has the version of Windows and numbers.

Nothing is expected beforehand. What Windows prints is what is right.

## Results, 2026-12-28

[Windows 10](result-windows10.txt) 19045 and [Windows 11](result-windows11.txt) 26300 are the same, x86_64 and i686 too. For all four drags, the caption included:

- WM_ENTERSIZEMOVE and the time of the drag: the button is down, for GetAsyncKeyState() and for GetKeyState().
- **WM_EXITSIZEMOVE: up.** WM_SYSCOMMAND returns after that, up.
- The window gets **no** WM_LBUTTONUP, no WM_NCLBUTTONUP and no WM_MOUSEMOVE with the button.
