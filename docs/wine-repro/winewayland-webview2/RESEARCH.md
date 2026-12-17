# Source research

## Windows public APIs and measurements

Use public documentation to choose observations. Obtain expected values from the offline Windows reference.

| Contract to investigate | Observable behavior |
| --- | --- |
| HWND parent versus owner, cross-process child, SetParent and SetWindowPos | Record parent, owner, PID, child styles, client rectangle, mapping and which color is visible before and after raise, hide, resize or reparent. Measure owned popup placement independently. [Window features](https://learn.microsoft.com/en-us/windows/win32/winmsg/window-features) · [SetParent](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setparent) |
| GetDC/ReleaseDC, BeginPaint/EndPaint, GdiFlush and InvalidateRect | Record return values, update bounds, paints and visible color changes. Compare input-triggered first visibility and repeat invalidation. [GetDC](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdc) · [BeginPaint](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-beginpaint) · [GdiFlush](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-gdiflush) · [InvalidateRect](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-invalidaterect) |
| WS_CLIPCHILDREN, WS_CLIPSIBLINGS and update regions | Vary each style independently and sample pixels inside/outside the resulting overlap. [Window features](https://learn.microsoft.com/en-us/windows/win32/winmsg/window-features) |
| DirectComposition visual trees and surfaces, DXGI resource sharing | If implicated, measure creating the device, target, visual and surface, attaching content, commit and visible update. Test cross-device handle open and synchronized visibility separately. [Architecture](https://learn.microsoft.com/en-us/windows/win32/directcomp/architecture-and-components) · [Basic concepts](https://learn.microsoft.com/en-us/windows/win32/directcomp/basic-concepts) · [Shared handles](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgiresource1-createsharedhandle) |
| WebView2 windowed, visual and window-to-visual hosting | Measure controller creation, navigation, repeated visible frames, input delivery, bounds and focus. A visual controller adds a host visual and explicit input routing. Measure rasterization and monitor transitions for the selected mode. [Hosting modes](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/windowed-vs-visual-hosting) · [Controller API](https://learn.microsoft.com/en-us/microsoft-edge/webview2/reference/win32/icorewebview2controller) |

The [GDI reference](TEST-PLAN.md#stage-a-measurements-2026-12-09) is complete on Windows 10 for both architectures. A standalone WebView2 host remains optional. The existing Windows Vulkan child-stack measurement (A/B/B across the three scenarios) is a separate control.

## Wine and Wayland paths

1. User32 forwards paint and DC operations to win32u. Gdi32 uses the selected DC's GDI driver. Wineserver maintains the shared HWND tree, owner and sibling order, update regions and visible-region computations. In `win32u/dce.c:update_visible_region`, the server reply identifies the top HWND and clip. Win32u binds a local top-level `window_surface` if available. A foreign top HWND yields `WND_OTHER_PROCESS`, so the DC goes through the driver's no-surface path.
2. `winex11.drv/init.c` registers `X11DRV_GetDC`. The driver can bind a host X drawable via the top HWND's whole-window XID. This gives it a route for drawing when the process has no local Wine window surface. Native Wayland registers `WAYLAND_CreateWindowSurface` and has no corresponding GetDC hook. Its software flush eventually calls `set_window_surface_contents`, attaches SHM, damages the buffer and commits it. The likely missing step is a route from the foreign DC into an owner-presentable backing store. Source establishes the branch, while the paired test establishes its visual consequence.
3. Wayland surfaces and role objects belong to their connection. A client cannot pass its object IDs to another connection as usable surface references. A subsurface has a parent on the same connection. Position and stacking take effect with parent commit, while synchronized subsurface content can be cached until parent commit. Buffer reuse follows compositor release and must respect any other active users. Shared mapped pixels or exported resource handles and a presenting connection remain possible. [Wayland protocol](https://wayland.freedesktop.org/docs/html/apa.html)
4. Win32u client surfaces used by graphics presentation are a separate route from GDI backing storage. The v3 candidate orders client subsurfaces in HWND painter order and keeps owned popup surfaces above that stack. It avoids updating win32u client surfaces while holding the driver window-data lock, replaces subsurfaces when parent identity changes, and checks generation around snapshot and apply. A tree mutation can still race notification. Reuse its lifetime and lock discipline in any follow-up. Popup geometry is a separate open issue. [Patch notes](https://github.com/Harvi654/winum/blob/ddce8ad/docs/patches/winewayland-client-subsurface-zorder.md)
5. Wine 11.23 implements `DCompositionCreateDevice`, `DCompositionCreateDevice2` and `DCompositionCreateDevice3` as `E_NOTIMPL` in `dlls/dcomp/device.c`. Its `dcomp.spec` marks `DCompositionCreateSurfaceHandle` as a stub. This establishes a capability gap. An isolated hosting result is needed to show whether the failing CAD configuration requires these calls. D3D11 and DXGI resource sharing are relevant if the runtime produces a shareable frame whose handoff fails. Source diff from Wine 11.23 to the pinned upstream HEAD showed no change in `win32u/dce.c` or `dlls/dcomp`, and only a keyboard change in `winewayland.drv`. This comparison gives no evidence that the identified DCE restriction was removed. It does not cover every change affecting visibility, frame generation or runtime startup. [Wine source](https://github.com/wine-mirror/wine/tree/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987)

## Public reports checked December 9

- Wine #58921, **UNCONFIRMED**, covers newer Windows-version settings and runtime compatibility. Keep runtime startup/navigation separate from GDI presentation. [#58921](https://bugs.winehq.org/show_bug.cgi?id=58921)
- Wine #59370, **CLOSED DUPLICATE** of #58921. Reporter points to WebView2 109 blank output and shared texture/compositor paths. The disposition does not establish a fix. [#59370](https://bugs.winehq.org/show_bug.cgi?id=59370)
- Wine #35456, **UNCONFIRMED**, describes missing foreign child drawing on the Mac driver, a useful comparable symptom. [#35456](https://bugs.winehq.org/show_bug.cgi?id=35456)
- Wine #41161, **UNCONFIRMED**, concerns X11 repaint of another process's embedded window. The reported direct-X-drawing experiment is specific to X11. [#41161](https://bugs.winehq.org/show_bug.cgi?id=41161)
- WebView2Feedback #5720, **open**. Reporter describes initial or stale frame with active DOM, a SwiftShader initialization issue and further WARP/DirectComposition dependencies. Follow-ups include a separate cross-process GDI observation. These are configuration-specific reports. [#5720](https://github.com/MicrosoftEdge/WebView2Feedback/issues/5720)
- The CAD handoff identifies public neutron-wine as context for subsurface ordering. No neutron-wine changes were imported. Its implementation was outside this initial GDI source comparison. [CAD handoff](https://github.com/Harvi654/winum/blob/2254d7b/docs/wine-repro/winewayland-cad/HANDOFF-zorder.md)

All source analysis used public documentation, Wine and repository materials. The historical draft and reproducer are archived in the Inventor repository. [Reproducer](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/tree/efefac188c6a5faf4a76ba53398460174c4847e3/docs/wine-repro/winewayland-cross-process-gdi) · [Draft](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/blob/efefac188c6a5faf4a76ba53398460174c4847e3/docs/archive/own-wine-build/patches/drafts/win32u-foreign-process-gdi.patch)

## Application presentation trace, 2026-12-10

AutoCAD WebView2 PID 8e4 creates a Vulkan client surface for HWND 301bc,
which belongs to WebView2 PID 790. Its parent 301c2 and root 400cc are
owned by acad.exe PID 35c. The renderer reports 663 client updates
on that HWND, no client reconfigure, and 332 win32u queue-present calls
across the process. PID 790 also logs 29 window-DC blits and 98 DC
updates without a backing surface for the same HWND. Process-wide
present counts are not per-swapchain success counts.

Inventor's WebView2 presenter logs 153 GDI window-DC blits and 153
updates without a backing surface against HWND 4018e. That window
belongs to a different WebView2 process and has Inventor-owned parent
50158. The observed Vulkan window has its own WebView2 root, only two
client updates and no logged queue presents. The default AutoCAD Vulkan and Inventor GDI
paths need separate investigations. Both observations are from maintainer
filtered traces and do not establish which individual pixels were drawn.

## Follow-up under forced GL

Wine 11.23 `dlls/win32u/opengl.c` allocates texture storage in
`create_opengl_swapchain` and calls `p_texture_export`. The EGL
export and import hooks can share that storage even with placeholder
D3DKMT objects. [AutoCAD](https://github.com/Harvi654/winum/blob/topic/winewayland-cad/docs/wine-repro/winewayland-cad/README.md) rendered the full page in trial
48585142143 with zero incomplete FBO messages. A later synthetic
[RGBA8 comparison](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md#paired-rgba8-results) isolated the producer
format problem for `visible-child`. The interrupted upstream suite has
no demonstrated hang cause. See [decisions](ARCHITECTURE-OPTIONS.md).
