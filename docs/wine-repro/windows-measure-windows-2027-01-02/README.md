# Windows: states of a window, and small windows with a hidden owner

Four minutes, no network, **the resolution of the screen isn't touched.** Run `run-measure.bat` in the offline VM, Windows 10 and 11, and send `result-windows.txt`. Close or minimize other windows before, **and leave the mouse alone:** windows come and go, and the program clicks by itself. The pictures of the screen stay in memory, only numbers are written. Artifact `measure-windows` of "Build Windows measurement package". The protection of Windows stays on.

- [window-states.exe](../winewayland-window-states/README.md), 31 steps, prints the state after each. It has no expected values.
- `window-states.exe quick`, whether the last of some quick changes counts.
- [popup-target.exe](../winewayland-popup-target/README.md), 18 cases, PASS or FAIL. A FAIL on Windows means that the test expects the wrong thing.

Both as x86_64 and i686. The last line is `END`.

## Results of the first version

**Windows 10 (19045.6466) and Windows 11 (26300.10251), 2027-01-01.** [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt), only the empty lines are taken out. x86_64 and i686 are the same, and both systems too, but for the size of the screen.

**window-states:** each window has the state that the program wanted, in all 31 steps. So minimized stays minimized (5, 25), of two changes at once the last one counts (15, 16), and a window of a fixed size can be maximized (20).

**popup-target:** 17 of 18 right, as expected. T5 "on the screen it stays" failed in all four runs: the window exists and is visible, but isn't seen. **The test was wrong there [?]:** it destroyed the active window of the program, so the system activated another one, most likely the console that lies over the place. Now another window of the program is the active one, and the program tells which window is at that place. It was, see below.

## Results of the second version

It has that correction, and two calls more: `window-states.exe quick`, 60 times two to five changes at once.

**The same two systems, 2027-01-01.** [Windows 10](result-windows10-second.txt), [Windows 11](result-windows11-second.txt). x86_64 and i686 are the same.

| | Windows 10 | Windows 11 |
| --- | --- | --- |
| window-states, 31 steps | as the first time | as the first time |
| quick, 60 rounds | 0 wrong states, 0 wrong sizes | 0, 0 |
| popup-target, 18 cases | **18 right** | **18 right** |

So T5 was a fault of the test, and what the two tests expect is what Windows does.

**One difference to Wine:** a window that was maximized and then minimized is a **normal** one after SW_SHOWNORMAL. In Wine it is a maximized one. [More about that](../win32u-minimized-commands/README.md).
