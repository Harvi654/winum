# Candidate: win32u-remote-swapchain-finish

Status: L0 (built in the Inventor flake on wine-11.23 with the Wayland
candidates, 2026-12-18). Synthetic reproducer fixed (Hyprland, scale
1.25, NVIDIA); Inventor 2027: the Home page stays drawn across maximize
toggles (user check, 2026-12-18). `frametest.c` here is a copy; the
maintained one is in `tools/wayland-harness/`.

## Problem
Inventor 2027 on the Wayland driver with the GPU WebView: after the main
window is maximized and restored a few times, the Home page (WebView2)
often goes black.

## Cause
WebView2 draws from its GPU process into a child window of Inventor's
main window. Since Wine 11.x an OpenGL window whose toplevel belongs to
another process presents through a swapchain shared with that process:
the GPU process renders into a swapchain image, calls `glFlush()` and
posts `WM_WINE_SWAPCHAIN_PRESENT`; Inventor's process imports the image
and blits it to the window's client surface.

`glFlush()` doesn't wait for the rendering. When the window or its
toplevel changes size, the swapchain is created again with new images,
and the presenting process could blit an image before it was drawn: a
new image is empty, so the window showed black. An application that
draws every frame hid this (the next frame came 16 ms later, into an
image that already had content); one that draws only when its window
changes (WebView2) stayed black.

How it was found: `frametest.c` (here) with `remote lazy`, run in a
nested Hyprland, tiled / maximized / floating toggles through `hyprctl`
and a screenshot after each (`grim`): the GL child was black after
2 to 5 of 10 runs. `+wgl,+d3dkmt` showed both frames of the child
presented 10 ms after the swapchain was created; `WAYLAND_DEBUG=client`
showed both buffers committed on the client surface; the child drawing
once more 1 s later (`late`) was never black. With `glFinish()` instead
of `glFlush()`: 0 of 12 runs black (`remote lazy`), 0 of 6 (`remote`).

## Fix
`blit_framebuffer_surface()`: `glFinish()` instead of `glFlush()` before
`framebuffer_swapchain_queue_present()`.

## Limits / open
- `glFinish()` makes the presenting thread of the application wait for
  its GPU each frame (only for windows of another process's toplevel).
  A fence shared with the other process would avoid the wait.
- The presenting process releases the image after its own blit was
  queued, not finished; that could tear, not show black.
- No Wine test: it needs two processes and GPU timing.

## How to test (Inventor flake)
Add `"win32u-remote-swapchain-finish"` to `wineCandidates` (with
`winewayland-gl-other-process`), Wayland GPU WebView. Toggle maximize
of the main window a few times: the Home page stays drawn.
