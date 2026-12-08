# winex11: Vulkan presentation of child windows reaches the screen one frame late

Status: investigation (2026-12-08), hypothesis confirmed with the reproducer under Wine. Not a patch yet.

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

## Upstream

Checked 2026-12-08 against the Wine mirror on GitHub: no commit after
wine-11.23 up to master of 2026-12-07 (`9375e13e1e`, including
wine-12.0-rc1) changes `dlls/win32u/vulkan.c`'s present path,
`dlls/winex11.drv/init.c`, `dlls/winex11.drv/vulkan.c` or
`dlls/win32u/window.c`'s client surface code; the only commit touching
these files adds a D3DKMTEscape call.

## Reproducer

`present-lag.c`: a D3D11 flip-model swap chain on a child window
(`present-lag.exe child`, default) or on the top-level window
(`present-lag.exe top`). Each wheel notch or Space press clears to the
next of red, green, blue and presents once; nothing else on the window
changes. Expected on Windows: the colour changes with each notch.
Expected under Wine with DXVK if the hypothesis holds: `child` shows the
previous colour until the next event, `top` does not; with wined3d,
neither does.

`present-lag.exe child auto` (or `top auto`) measures instead of
waiting for input: 30 presents, 250 ms apart; after each it reads the
pixel at the centre of the swap chain window from the screen
(`GetDC(NULL)`, `GetPixel`) every millisecond for up to one second and
prints the colour right after `Present()` returned and the time until
the new colour was on the screen. Under Wine on XWayland the screen read
may not see the window at all; the visual check is the Wine result.

`present-lag-vk.c` is the same test with Vulkan itself (FIFO swap
chain, `vkCmdClearColorImage`, `vulkan-1.dll` loaded at run time), the
path the Wine fix will change. Its `auto` mode polls the screen without
dispatching any message in between, so a frame that needs another event
to reach the screen shows as "did not". On Windows it gives the
reference for a Wine test in `dlls/vulkan-1/tests`; under Wine with a
readable screen (Xvfb in CI) it shows the bug as a number.

Built by "Build MEASURE bundle" with
`docs/wine-repro/winex11-vulkan-offscreen-present/measure.list`.

## Results

| Date | System | Run | Result |
| --- | --- | --- | --- |
| 2026-12-08 | Wine trial 11.23-2 (`test-run/winum-11.23-2-trial`), prefix `acad-gfx`, DXVK 2.7.1, KDE Plasma 6 Wayland, RX 9060 XT, RADV | `child`, wheel and Space | one colour behind until the next event (visual, maintainer) |
| 2026-12-08 | same | `top` | each colour at once |
| 2026-12-08 | same, `WINEDLLOVERRIDES=dxgi,d3d11=b` (wined3d) | `child` | each colour at once |
| 2026-12-08 | same, DXVK, build `83db62c` | `child auto`, `top auto` | not measurable: the screen read returns 000000 for every pixel (XWayland root window), 30 of 30 "did not" in both modes; the visual runs above are the Wine result |

| 2026-12-08 | Windows 10 19045.6466 x86_64, the maintainer's own hardware (dual boot, RX 9060 XT, AMD's driver, DWM), build `83db62c` | `child`, `top`, wheel | each colour at once in both (visual, maintainer) |
| 2026-12-08 | same | `child auto` | 30 of 30 on the screen; the first screen read after `Present()` already showed the new colour 30 times; 19.7-33.8 ms, mean 27.1 ms ([result](results/windows10-x86_64-child-auto.txt)) |
| 2026-12-08 | same | `top auto` | 30 of 30; new colour at the first read 29 times, once the old one; 18.5-34.9 ms, mean 27.5 ms ([result](results/windows10-x86_64-top-auto.txt)) |

| 2026-12-08 | Wine trial 11.23-2, prefix `acad-gfx`, RADV (no fix) | `present-lag-vk child`, wheel | one colour behind: the screen shows the colour of the previous notch (visual, maintainer: "red, roll, green, roll, blue, roll, red, roll, red, roll, green") |
| 2026-12-08 | same | `present-lag-vk child`, more runs | not regular: sometimes every colour at once, sometimes stuck on one colour after about four notches, sometimes on several notches in a row (maintainer) - a race between the host's presentation and win32u's copy, as the hypothesis expects |
| 2026-12-08 | same | `present-lag-vk top` | each colour at once |
| 2026-12-08 | Windows 10 19045.6466, `present-lag-vk` (`present-lag-vk-x86_64.exe` SHA-256 `8f039ee2...`), AMD Radeon RX 9060 XT, FIFO, 2 images | `child`, wheel | each colour at once (visual) |
| 2026-12-08 | same | `child auto` (544x361) | 30 of 30, new colour at the first screen read 30 times, 19.0-35.0 ms, mean 26.7 ms ([result](results/windows10-x86_64-vk-child-auto.txt)) |
| 2026-12-08 | same | `top auto` (624x441) | 30 of 30, new colour at the first read 29 times, once the old one, 19.5-34.5 ms ([result](results/windows10-x86_64-vk-top-auto.txt)) |

The Windows run is a behaviour check on real hardware, not a measurement
in the offline VM (the VM has no GPU). The times include the screen read
itself: `GetPixel` on the screen DC under DWM takes about one or two
frames, so "first read already new" means the frame was on the screen
within that read. What matters for Wine: on Windows a presented frame
reaches the screen by itself within about two frames, for a child
window as for a top-level one, without any further event.
