# Cross review: winewayland-remote-child-zorder (Claude, 2026-12-16)

Reviewer: Claude (Opus 5.5), not the author (written with Codex). Read in
full: `winewayland-remote-child-zorder.patch` at `e01445d` (411 lines:
`dlls/win32u/{message,opengl,window}.c`, `win32u_private.h`,
`include/wine/gdi_driver.h`, `dlls/winewayland.drv/{opengl,wayland_surface,window}.c`,
`waylanddrv.h`), the candidate README and patch page at `cfffb68`.
Compared with Wine 11.23 (`dlls/win32u/window.c` client surface lifetime,
`dlls/win32u/opengl.c` remote swapchain, `dlls/winewayland.drv/*`) and
with z-order v3 as merged in `topic/winum-11.23-2` (`144ea4e`). Not run
here.

## Verdict

No P1. Two P2 items are about validation, not about the code paths read:
the synthetic GL test does not reach the remote swapchain yet, and the
Windows reference for hide and cover is pending. The decisive check is
the maintainer's AutoCAD run; the candidate can be tried now.

## Checked

- **Locking.** `wayland_update_remote_client()` calls
  `wayland_detach_remote_client()` with `win_data_mutex` held; the mutex
  is recursive (`PTHREAD_MUTEX_RECURSIVE` in `window.c`), so the nested
  lock is fine. Driver callbacks reached from win32u under
  `surfaces_lock` (`update`, `detach`, `present`) take `win_data_mutex`
  after it - the order v3 established. `wayland_remote_order_changed()`
  releases `win_data_mutex` before `update_client_surfaces()`, so the
  inversion fixed in v3 is not reintroduced. `invalidate_opengl_swapchains()`
  calls the refresh after `release_win_ptr()`.
- **Lifetime of `remote_clients` entries.** A client leaves the list in
  `wayland_detach_remote_client()`. win32u calls the driver's `detach` in
  `client_surface_detach_locked()` before `destroy`
  (`client_surface_release_locked()`), and the patch adds a `detach` when
  a surface is moved to `unused_surfaces`, so no freed or cached client
  stays in the list. Destruction order of the Wayland objects (outer
  subsurface, content role, container, surface) is valid.
- **Selection.** Remote surfaces are not selected at creation; the first
  owner-side present reaches `set_client_surface()` from
  `wayland_client_surface_present()` and selects the newest client for the
  HWND, detaching an older one (swapchain recreation on resize).
- **Stacking.** v3's painter walk now finds remote clients by HWND and
  stacks the container; owned popups go above it as above any local
  client. Generation check (`toplevel_id`) kept.
- **Hide without present.** The transparent 1x1 container is unmapped on
  hide and mapped on show, so the EGL content reappears without a
  producer swap; hidden frames are released without drawing.
- **Order-only invalidation.** `apply_window_pos()` marks an invalidation
  order-only only when window and client rectangles are unchanged and the
  change is a show/hide or z-order change; every other case invalidates as
  before. The flag travels in `lParam` of the existing internal message.

## P2

1. The GL reproducer stops after its first sample with `GL_INVALID_OPERATION`
   (0x506) and incomplete framebuffers on the baseline and the candidate,
   before a remote swapchain exists, so hide, cover and slot release have
   no synthetic coverage. For `l3-only` the page needs a reproducer that
   exercises them; fix the probe (likely the same incomplete-framebuffer
   case as in the upstream `opengl32` run of 2026-12-10) or record why the
   AutoCAD run stands in for it.
2. The Windows reference for the new hide/show and cover/uncover phases is
   pending (offline VM run). The expected behaviour for "hidden" and
   "covered by a sibling of the owner" must come from it before the patch
   page claims either.

## P3

1. Multi-DLL patch (win32u + winewayland + `gdi_driver.h`, driver version
   110 -> 111): say in the header why (the owner learns order changes
   through win32u's swapchain invalidation; the driver keeps the surface).
2. Every z-order or show/hide change in the owner process now refreshes and
   restacks while a remote drawable exists; cheap, but worth one line of
   measured cost (SetWindowPos rate in AutoCAD) on the page.
3. `refresh_remote_order` doubles as the "this is a remote drawable" flag;
   a comment at the struct field saying so would help a Wine reader.

## For L4

AutoCAD Start page with `--use-angle=gl` and `EmulateModeset` for
WebView2: after Open the drawing is in front without moving the mouse;
the Start tab brings back a usable page while the drawing stays open;
switching several times does not leave a stale page or a hole; no hang.
Then the Vulkan and layered controls unchanged.
