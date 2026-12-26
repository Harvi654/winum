# OpenGL in a window of another process loses its frame

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-5. Goes on top of
[win32u-gl-resize-keeps-frame-v2](../win32u-gl-resize-keeps-frame-v2/README.md) in the pull request 14 order.

In plain words: the browser draws Inventor's Home page into a window that belongs to another program. Wine kept its notes about a window
only in the program that owns it. So the browser was handed a new, unwashed sheet each time it came back to the window, and it
learned that the window had grown only after it had drawn.

## Cause

- set_window_opengl_drawable(), get_window_current_drawable() and get_window_unused_drawable() skip `WND_OTHER_PROCESS`. When the context leaves such a window, nobody
  holds the drawable, and it is destroyed with its frame. Coming back creates new buffers, which nobody clears. SwapBuffers() then shows what was in
  that memory before: often an older frame with another width, so it looks like tiles that are moved step by step.
- update_client_surfaces() runs in the process that calls SetWindowPos(). The drawing process keeps the old size until opengl_drawable_swap(),
  after the frame was drawn. glViewport() and glClear() look at the size, but at the old one.

Not caused by pull request 14 or by the core. They only made such windows visible with the Wayland driver.

## Measured, 2026-12-26

Container without a GPU, a test build in which new buffers have a color of their own and images are really shared between the processes.
[foreign.c](../../../docs/wine-repro/win32u-gl-foreign-window/README.md), right corners of four in the front buffer, x86_64 before, x86_64 and i686 after:

| Case | Before | After | Own window |
| --- | --- | --- | --- |
| window larger, then a whole new frame | 2 | 4 | 4 |
| window smaller, then a whole new frame | 2 | 4 | 4 |
| frame drawn, another window current, back, swap | **0, only undrawn memory** | 4 | 4 |
| the same with no window current | **0, only undrawn memory** | 4 | 4 |
| swapped by another thread | **0, only undrawn memory** | 4 | 4 |
| SwapBuffers() without a context | 0, returns FALSE | 4 | 4 |

Chromium 142 (`--use-angle=gl`), its window changed 30 times from another process:

| | Before | After |
| --- | --- | --- |
| size changed, frames with a part that was not drawn | 14 of 57 | 0 of 55 |
| size changed, and hidden and shown | 14 of 105 | 0 of 102 |
| two windows: new buffers created | 15 | 2 |
| two windows: frames that were only undrawn memory | 1 of 73 | 0 of 85 |

"After" is with both new patches.

With a page that does not move the bad frame stayed until the next one. That fits to the black part at the right side and to the scrambled page in Inventor
with pr14-core-4. That these are the cause there is a conclusion until pr14-core-5 runs.

**Cost:** glViewport() in a window of another process takes 20 microseconds instead of 0.2, one request to the server. The first version asked for everything
again and took 130. Chromium makes about 25 such calls a frame, so about half a millisecond. Windows of the own process are not touched.

The other tests are in [review-v10](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/review-v10.md).

## Open

- **Windows is not measured yet.** The expectation is that a window has one set of buffers, whoever draws.
  [Package](../../../docs/wine-repro/windows-measure-gl-2026-12-26/README.md).
- A drawable stays until its window is gone, and is freed at the next change to such a window or with the process. For own windows it is the
  same, but there it is freed with the window.
- A window that changes between glViewport() and SwapBuffers() still gives a frame of the old size.

<!-- winum-test: pending: foreign.c has to run on Windows first -->
