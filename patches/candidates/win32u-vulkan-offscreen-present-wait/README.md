# Candidate: win32u-vulkan-offscreen-present-wait

Work in progress, never in a normal build.

## What it fixes

AutoCAD 2027's wheel zoom through DXVK or vkd3d-proton stops until the
next mouse move: Wine copies an offscreen (child window) Vulkan surface
to the screen before the host has presented the new frame, so the
previous frame is shown until the next present. Investigation,
reproducers and results:
[`docs/wine-repro/winex11-vulkan-offscreen-present/`](../../../docs/wine-repro/winex11-vulkan-offscreen-present/README.md).

## What it does

In `win32u_vkQueuePresentKHR`, before `client_surface_present` copies an
offscreen surface, wait (at most 100 ms) for that present id with
`vkWaitForPresentKHR` / `vkWaitForPresent2KHR` - the client's own id, or
one win32u adds when the client uses none. The host device gets
`VK_KHR_present_id` and `VK_KHR_present_wait` when the host supports
them. Like the OpenGL path, which waits with `glXWaitForSbcOML`.

## Status (2026-12-08)

- v1 written against Wine 11.23; applies with `--fuzz=0`; not built yet.
- Missing before it can go further: the Vulkan measurement on Windows
  (`present-lag-vk`), then the Wine test in `dlls/vulkan-1/tests` from
  those values (test first), L0, L1 (Windows with a Vulkan driver: the
  offline VM has none - the maintainer decides between the dual boot
  and `l3-only`), L2 (`vulkan-1`, `win32u`, `d3d11`/`dxgi` neighbours),
  cross review, L4 in AutoCAD (DirectX 11 with DXVK and DirectX 12 with
  vkd3d-proton) and Inventor.

## Open points

- Clients that enabled `presentId` themselves but pass no id for a
  present are not waited for (win32u cannot add ids without breaking
  their ordering).
- `VkPresentId2KHR` is waited for only on swap chains created with
  `VK_SWAPCHAIN_CREATE_PRESENT_WAIT_2_BIT_KHR`.
- The wait blocks the presenting thread up to one presentation (FIFO:
  up to a refresh), as a vsynced Present does on Windows.
