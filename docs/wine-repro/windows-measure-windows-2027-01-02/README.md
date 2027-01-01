# Windows: states of a window, and small windows with a hidden owner

Two minutes, no network, **the resolution of the screen isn't touched.** Run `run-measure.bat` in the offline VM, Windows 10 and 11, and send `result-windows.txt`. Close or minimize other windows before, **and leave the mouse alone:** windows come and go, and the program clicks by itself. The pictures of the screen stay in memory, only numbers are written. Artifact `measure-windows` of "Build Windows measurement package". The protection of Windows stays on.

- [window-states.exe](../winewayland-window-states/README.md), 31 steps, prints the state after each. It has no expected values.
- [popup-target.exe](../winewayland-popup-target/README.md), 18 cases, PASS or FAIL. A FAIL on Windows means that the test expects the wrong thing.

Both as x86_64 and i686. The last line is `END`.

## Results

Not run yet.
