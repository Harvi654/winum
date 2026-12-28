# Candidate: win32u-swapchain-presenter-thread

Status: L0 pending (applies after `patches/series`, the Wayland
candidates and `win32u-remote-swapchain-finish` on wine-11.23; checked
in a local build tree); Inventor end to end in the harness passed
(test log). Second version; the first one left the WebView empty in
Inventor (below). Needs `winewayland-current-client-surface` v2.

## Problem
Inventor 2027 on the Wayland driver with the GPU WebView: for a while
after Inventor starts, the Home page doesn't react to the mouse:
hovering over the recent files doesn't change their styling. Later it
works normally.

## Cause
WebView2 draws from its GPU process into a child window of Inventor's
main window. Since Wine 11.x an OpenGL window whose toplevel belongs to
another process presents through a swapchain shared with the
toplevel's process: `d3dkmt_swapchain_create_remote()` sends
`WM_WINE_SWAPCHAIN_CREATE` to the toplevel window (100 ms timeout) and
each frame is posted to it as `WM_WINE_SWAPCHAIN_PRESENT`. These are
handled by the thread of Inventor's main window. While Inventor starts
up, that thread is busy for long stretches: frames waited for it, and
creating a swapchain (after every resize) failed after 100 ms, so the
frame was dropped. WebView2 draws only when something changes (a
hover), so a dropped or late frame is a missing or late hover effect.
The FIXME at the send names the problem ("some window may not be
actively processing messages").

Measured with `tools/wayland-harness` (`frametest dpi remote busy`: the
main window's thread sleeps 300 ms each second; the other process draws
every 200 ms), time from the other process queuing a frame to the
toplevel's process presenting it (`+d3dkmt,+wgl` timestamps,
`lat.py`):

| | idle | busy |
| --- | --- | --- |
| before | median 2 ms, max 4 ms | median 2 ms, p90 258 ms |
| after | median 1 ms, max 3 ms | median 1 ms, p90 2 ms |

With the thread blocked for 400 ms out of 500, the swapchain could not
be created at all and the other process stopped drawing.

## Fix
- user32 gets a callback, `NtUserStartSwapchainPresenter`, that starts a
  thread calling `NtUserCallNoParam(NtUserCallNoParam_RunSwapchainPresenter)`;
  win32u creates a message-only window there and gets messages (the
  swapchain messages are internal, handled while getting them).
- `create_opengl_swapchain()`, on the first request in a toplevel's
  thread, starts that thread (once per process), sets the property
  `__wine_swapchain_presenter` on the toplevel to its window and sends
  the request on. The swapchains it creates are in the presenter
  window's list; the swapchain description keeps the real toplevel.
- `d3dkmt_swapchain_create_remote()` sends to the window named by the
  toplevel's property (or the toplevel), and the opened swapchain keeps
  that window for its present and destroy messages.
- `invalidate_opengl_swapchains()` posts to the presenter window when
  it has swapchains, also for a toplevel of another process. A posted
  invalidation is handled after the swapchain creation that the other
  process *sends* for the window's new state (Wine handles sent
  messages first), so it must not free that new swapchain: the message
  carries the time of the window change (`NtQueryPerformanceCounter`,
  the same clock in every process) in `lparam`
  (`invalidate_opengl_swapchains_time()`). A swapchain created after
  that time is left alone; an older one is kept if its window still has
  the same client size and toplevel, and freed otherwise.
- The handler of `WM_WINE_SWAPCHAIN_INVALIDATE` then calls
  `update_client_surfaces()` for the window's toplevel: the window was
  changed by another process, so the client surfaces this process
  holds for it (the GL child's subsurface) are shown or hidden again
  for the window's new state. Without it a kept swapchain could stay
  on a surface that the driver had hidden while the toplevel was being
  replaced (float/unfloat).

First version: it kept a swapchain whose window had the same toplevel
and size, but without the time order and without the surface update.
That passed the harness, but in Inventor a float/unfloat (and on the
user's screen, from the start) left the Home page white or black: the
kept swapchain's subsurface stayed hidden, or an older subsurface of
the same window covered it (the second part was a bug of
`winewayland-current-client-surface`, fixed there in its second
version), and WebView2, which draws only on changes, never drew again.
Freeing every swapchain created before the change (an intermediate
version) fixed that but freed and recreated swapchains on every move
of the child, which showed as black gaps of up to 6 s in `frametest
custom remote`; with the surface update keeping a fitting swapchain is
safe again.

## Test log
- 2026-12-18, harness, nested Hyprland at 1.25, NVIDIA: latency table
  above; scenario (tiled, maximized, floating) with `custom remote lazy`,
  `remote lazy`, `custom remote`, `custom remote lazy busy`: GL child
  drawn in every step, 0 of 6 runs failing.
- 2026-12-20, first version in Inventor (result-wl-19): Home page
  white for the user. Reproduced in the harness running Inventor itself
  (test copy of the prefix state): empty (black) WebView after a
  float/unfloat; trace showed "keeping swapchain" and no present after
  it.
- 2026-12-20, intermediate version (frees all swapchains created before
  the change), harness `frametest`: `custom remote
  lazy`, `remote lazy`, `custom remote lazy busy`, `custom`: GL child
  drawn in every step, 2 runs each. `custom remote` (draws every
  200 ms and moves its child to the same place every 200 ms, so every
  move invalidates): 1 of 2 runs had one step black for 2-6 s, then
  drawn; presents never stopped.
- 2026-12-20, final version (time order, keep if it fits, surface
  update) with `winewayland-current-client-surface` v2, harness
  `frametest`: `custom remote`, `custom remote lazy`, `remote lazy`,
  `custom remote lazy busy`, `custom`, `dpi`: GL child drawn in every
  step, no transient black, no frame stripes.
- 2026-12-20, same build, Inventor 2027 in the harness
  (`tools/wayland-harness/inventor/e2e.sh`, test copy of the state):
  tiled start and maximized start, Home page drawn in all 11
  maximize/tile/float steps; the first hover over a recent file worked
  2-3 s after the Home page appeared, on the first try (row changes in
  about 0.2 s, back in about 0.2 s); hover still works after the steps.
  Before (result-wl-18, without this candidate): black after the second
  float/unfloat and no hover after the steps.
- 2026-12-21, with `winewayland-maximized-work-area` v5 and
  `winewayland-initial-toplevel-scale` (result-wl-25), four Inventor runs
  (second window beside it, alone, maximized at start): Home page drawn
  in all steps, hover 0.2 s on and off from 2-3 s after the Home page.

## Limits / open
- Touches user32, win32u, wow64win and `include/ntuser.h` (a new user
  callback id and NtUserCallNoParam code): larger than a driver fix.
- One presenter thread per process, started on first use, never ended.
- The X11 driver uses the same path (remote OpenGL children); not
  tested there.

## How to test (Inventor flake)
Add `"win32u-swapchain-presenter-thread"` after
`"win32u-remote-swapchain-finish"` to `wineCandidates`, Wayland GPU
WebView. Right after start, hover over the recent files on the Home
page: the styling follows the mouse.
