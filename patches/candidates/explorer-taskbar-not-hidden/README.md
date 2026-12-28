# The taskbar doesn't hide itself

Status: candidate, v2, reviewed on 2026-12-28 without a finding. Not in patches/series. v1 is in step3-bar and step3-frame, v2 in step3-fit.

In step6 and builds before it, as a part of the whole. That was right in AutoCAD and Inventor on KDE with step5 (2026-12-28). That says that nothing got worse, not that this patch was tested by itself.

In plain words: Wine told every program that the taskbar slides away when it isn't used. A polite program then leaves a narrow strip free at the edge of its large window, so that the mouse can fetch the taskbar. There is none to fetch.

SHAppBarMessage( ABM_GETSTATE ) is a stub in explorer that returns ABS_ALWAYSONTOP | ABS_AUTOHIDE. ABM_GETAUTOHIDEBAR, in the same file, says for each edge that there is no such bar. The patch takes ABS_AUTOHIDE away.

- v1 took only ABS_AUTOHIDE away. v2 returns 0, as Windows 10 and 11 [do](../../../docs/wine-repro/windows-measure-frame-2026-12-27/README.md). Measured in the container.
- **AutoCAD, 2026-12-27, KDE, step3-bar (v1): the strip of two lines at the bottom is gone.** [More](../../../docs/wine-repro/winewayland-window-edges/README.md).
- Open: Inventor, and a test in shell32/tests/appbar.c. A user can let the taskbar of Windows hide itself, so the test has to allow both.
