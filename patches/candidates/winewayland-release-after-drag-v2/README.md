# The button is released after a window was dragged, v2

Status: **trial**, waits for review. Not in patches/series. In step6. After winewayland-client-clip-v2.

The code is that of [v1](../winewayland-release-after-drag/README.md), only the lines around it are those of the new versions of the patches before it.

**Known deviation** (Codex's twelfth review, R87): Windows sends no WM_LBUTTONUP and no WM_NCLBUTTONUP after the drag, [measured](../../../docs/wine-repro/windows-measure-drag-2026-12-28/README.md). Here the window gets one, as the release goes through the input queue. It stays so for now: a window that believes the button is still held is the worse of the two. To be replaced by a way that only changes the state, after the rebase to Wine 12.0. A drag with the right button held too, and one ended with Esc, weren't tested.
