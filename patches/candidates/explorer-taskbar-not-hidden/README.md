# The taskbar doesn't hide itself

Status: candidate, trial. Not in patches/series. In step3-bar and step3-frame.

In plain words: Wine told every program that the taskbar slides away when it isn't used. A polite program then leaves a narrow strip free at the edge of its large window, so that the mouse can fetch the taskbar. There is none to fetch.

SHAppBarMessage( ABM_GETSTATE ) is a stub in explorer that returns ABS_ALWAYSONTOP | ABS_AUTOHIDE. ABM_GETAUTOHIDEBAR, in the same file, says for each edge that there is no such bar. The patch takes ABS_AUTOHIDE away.

- Measured in the container: the answer is 2 instead of 3.
- **Hypothesis:** this is the strip of two lines in AutoCAD. [Why](../../../docs/wine-repro/winewayland-window-edges/README.md).
- Open: what Windows answers ([package](../../../docs/wine-repro/windows-measure-frame-2026-12-27/README.md)), and with it whether ABS_ALWAYSONTOP is right, and a test in shell32/tests/appbar.c.
