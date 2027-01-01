# Windows: which width counts when a toolbar wraps

Less than a minute, no network. Nothing is shown, and **the resolution of the screen isn't touched.** Run `run-measure.bat` in the offline VM, Windows 10 and 11, and send `result-toolbar-parent.txt`. Artifact `measure-toolbar-parent` of "Build Windows measurement package". The protection of Windows stays on.

[wrap-parent.exe](../comctl32-toolbar-wrap-width/README.md#wrap-parentc), common controls 5 and 6, x86_64 and i686. 42 pairs of a parent and a toolbar, ten steps each. It has no expected values, and ends by itself after 90 seconds at the latest. The last line is `END`.

## Results

**Windows 10 (19045.6466) and Windows 11 (26300.10251), 2027-01-01.** [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt). Four runs each, all with `DONE` and `exit 0`, 420 lines, and all eight the same. [What they say](../comctl32-toolbar-wrap-width/README.md#the-result).
