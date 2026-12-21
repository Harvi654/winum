# Candidate: winewayland-gl-other-process

Status: L0 pending (applies with `--fuzz=0` after `patches/series` on
wine-11.23; not yet built), not tested in a program.

## Problem
On the Wayland driver, OpenGL drawing into a child window whose toplevel
belongs to another process is never shown. WebView2 (and other
Chromium/CEF hosts) do exactly this: the browser's processes create a child
of the host application's window and draw into it. With Inventor's Home
page on the Wayland driver the page stays blank (trace 2026-12-16: the
WebView2 browser process creates "Chrome Legacy Window" as a child of
Inventor's window; the Wayland driver never gives it a visible surface).

## Cause
`wayland_opengl_surface_create()` makes a `wl_egl_window` on the client
surface, and `wayland_client_surface_attach()` attaches that as a
subsurface of the toplevel's `wl_surface`. A `wl_surface` belongs to one
Wayland connection, so a process cannot attach to another process's
toplevel; the per-process window data lookup fails and nothing is shown.

## Fix (v2: win32u)
wine-11.23 already presents framebuffer surfaces remotely: with a target
drawable, `blit_framebuffer_surface()` acquires d3dkmt swapchain images
made in the toplevel's process and queues them there, and that process
blits them into its own drawable (`present_opengl_swapchain()`). It was
only used with emulated display mode changes. `get_window_unused_drawable()`
now also wraps the driver drawable in a framebuffer surface when the
window's toplevel belongs to another process. Driver-neutral; on X11 such
windows are then presented by the owner too (before: drawn straight into
the shared X drawable) - check X11 for regressions.

v1 called the EGL driver's `surface_create` from winewayland; that surface
has no target, so nothing was presented (trace: framebuffer_surface_swap
x46, no d3dkmt swapchain).

## Limits / open
- OpenGL only. Vulkan has no remote presentation in win32u, and GDI
  drawing into another process's window (Chromium with `--disable-gpu`)
  is dropped too (the Wayland driver has no `pGetDC`). For WebView2 this
  means a GL renderer: `--use-angle=gl`, GPU process enabled.
- Upstream's own counterpart for X11 is 0213e8f6 ("winex11: Use offscreen
  rendering for other process windows", after 11.23).
- Tests: Wine's `opengl32/tests` already render into another process's
  window and child window (5e7cbb8a, e92e54c9, 3f1c0437); they read pixels
  back, so they do not show what the compositor shows. L3 by the program.
- Review (2026-12-16, not measured): if
  `d3dkmt_swapchain_create_remote` fails (its 100 ms message timeout
  while the owner process is busy), every frame waits that long, and the
  fallback swap of the unused drawable goes to a never-mapped surface,
  which may block on frame callbacks with swap interval 1. Skipping that
  swap, or interval 0 for it, would avoid this.

## How to test (Inventor flake)
In `Autodesk-Inventor-for-Nix/flake.nix` set
`wineCandidates = [ "winewayland-gl-other-process" ];`, give Inventor's
WebView2 `--use-angle=gl` without `--disable-gpu`, and run
`nix run --override-input winum path:$HOME/work/winum .#inventor-2027-wayland`.
