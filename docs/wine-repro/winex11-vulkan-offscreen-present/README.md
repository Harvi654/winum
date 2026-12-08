# winex11: Vulkan presentation of child windows reaches the screen one frame late

Status: investigation (2026-12-08). Not a patch yet.

## Problem as the user saw it

AutoCAD 2027.1.1, mouse-wheel zoom in the drawing area: the view stops
after the wheel and is redrawn only with the next mouse move, Esc or
Backspace (Shift does not redraw it). Moving the mouse while scrolling
looks almost smooth. The maintainer's machine: KDE Plasma 6 Wayland
(Wine through XWayland), RX 9060 XT, RADV.

| Run (2026-12-08, prefix `/mnt/nvme/acad-gfx`, trial build of 11.23-2) | Zoom |
| --- | --- |
| DirectX 12, vkd3d-proton 3.0.1-winum-1 with DXVK 2.7.1's `dxgi` | stops |
| DirectX 11, DXVK 2.7.1 (`d3d12,d3d12core=` disabled for the run) | stops |
| DirectX 11, Wine's wined3d (`dxgi,d3d11,d3d12,d3d12core=b` for the run) | smooth |
| DirectX 11 with DXVK and `vk_xwayland_wait_ready=false` | stops |
| ... and `MESA_VK_WSI_PRESENT_MODE=mailbox` | stops |
| ... and `MESA_VK_WSI_PRESENT_MODE=immediate` | stops |

Every Vulkan path stops, OpenGL (wined3d) does not, and Mesa's own
presentation settings change nothing.

## Hypothesis

AutoCAD's drawing area is a child window. Wine 11.23 renders Vulkan
into child windows off screen (`needs_offscreen_rendering()` in
`dlls/winex11.drv/init.c`: every window whose parent is not the desktop):
the swap chain presents into its own redirected X window, and
`win32u`'s `vk_queue_present()` then calls `client_surface_present()`,
whose `X11DRV_client_surface_present()` copies that window to the
top-level one with `NtGdiStretchBlt` and `XFlush`. The host's
`vkQueuePresentKHR` only queues the presentation; the new image reaches
the redirected window later. The copy, made at once, takes the previous
frame. The new one is copied only by the next presentation, and that
comes only with the next event that makes AutoCAD draw again.

An upstream change already added the `XFlush` after the copy
(MR 9546, "winex11: Flush after presenting", in 11.23), for the same
"one frame behind" symptom; the flush sends the copy sooner but does not
wait for the presented image.

## Reproducer

`present-lag.c`: a D3D11 flip-model swap chain on a child window
(`present-lag.exe child`, default) or on the top-level window
(`present-lag.exe top`). Each wheel notch or Space press clears to the
next of red, green, blue and presents once; nothing else on the window
changes. Expected on Windows: the colour changes with each notch.
Expected under Wine with DXVK if the hypothesis holds: `child` shows the
previous colour until the next event, `top` does not; with wined3d,
neither does.

Built by "Build MEASURE bundle" with
`docs/wine-repro/winex11-vulkan-offscreen-present/measure.list`.
