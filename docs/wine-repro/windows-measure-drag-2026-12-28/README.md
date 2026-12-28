# Windows: the button while a window is dragged, and after

For [drag-release](../winewayland-drag-release/README.md). Built by `measure-windows.yml` as the artifact `windows-measure-drag`.

1. Verify SHA256SUMS, copy the folder into the offline Windows VM.
2. Run `run-measure.bat` and don't touch the mouse. Less than one minute, a blue window is dragged.
3. Send back `result.txt`. It has the version of Windows and numbers.

Nothing is expected beforehand. What Windows prints is what is right.
