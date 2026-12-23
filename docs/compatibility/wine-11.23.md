# How Wine 11.23 gets a CAD window onto Wayland

[Guide](README.md) · [Windows observations](windows.md) · [Integration checks](wayland.md)

This is a source reading of unmodified Wine at
`6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987`. The links below pin that
commit. The last section identifies changes already in winum-11.23-2.
These paths cover the initial CAD cases. Verify which path ran before
using this map to explain a failure.

**Source evidence only.** See [integration risks and falsification tests](integration-risks.md)
for path selection, foreign windows, IME lock order and Windows controls.

## Start with the visible symptom

| Symptom | First comparison | Next place to look |
| --- | --- | --- |
| The whole window loses its bottom edge only after drag-to-top | Client rectangle after the app handles sizing vs accepted compositor geometry | Configure round trip |
| A panel disappears only after switching drawings | Parent clip vs child destination, then sibling order | Client attachment and stacking |
| Buttons respond through a blank panel | Hit target vs visible owner of the pixels | Software damage, GL or Vulkan child, then overlap |
| Home stays on its last frame while the rest moves | Producer frame number vs image received and released by the top-level process | Remote GL handoff if that path is active |
| Freeze during resize or scale change | Two thread stacks or wait edges from the same interval | Lock order and surface lifetime |

## Two ways to change the same window

```mermaid
flowchart TD
    A["Application SetWindowPos"] --> B["win32u position and client calculation"]
    B --> C["wineserver window state"]
    C -->|reply| D["win32u applies result"]
    D --> E["Wayland window role and geometry"]
    D --> F["Refresh GL and Vulkan clients"]
    G["Compositor configure"] --> H["Wayland event and window message"]
    H --> I["Raw position request"]
    I --> B
    J["Software surface flush"] --> K["SHM attach and damage"]
    K --> L["Compositor"]
    F --> M["Client subsurface placement"]
    M --> L
    E --> L
```

Arrows show dependencies. Painting can happen later, and a client can
present repeatedly without a new position request.

**Application request.** [user32.spec](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/user32/user32.spec#L1117)
maps SetWindowPos to [NtUserSetWindowPos](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L4272-L4308).
Wine maps DPI and either handles the request locally or routes
WM_WINE_SETWINDOWPOS to the window thread. The asynchronous flag matters
on the cross-thread path. [set_window_pos](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L4174-L4195)
calculates position, adjusts flags and owned popup order when applicable,
calculates non-client space and selects a window surface.
[WindowPosChanging](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L418-L430)
can create driver data before the server call.

[apply_window_pos](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L2339-L2530) sends window,
client and optional extra rectangles plus insertion order and flags to the
[server handler](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/server/window.c#L2800-L2884). On success win32u
updates local state and calls the driver, invalidates GL swapchains and
refreshes client surfaces. The server's window order and the actual
Wayland stacking requests are separate observations.

**Compositor request.** [The configure handlers](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L126-L225)
collect state and can coalesce notifications. Follow WM_WAYLAND_CONFIGURE
to [wayland_configure_window](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L474-L626).
The ordinary size path maps dimensions, adjusts WS_MAXIMIZE where needed
and calls NtUserSetRawWindowPos. With internal set to FALSE,
[win32u](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L6277-L6290)
maps raw coordinates back to virtual ones and re-enters NtUserSetWindowPos.
Maximized, fullscreen and tiled states
set SWP_NOSENDCHANGING. The minimized restore case has a separate early
acknowledgement and SC_RESTORE path. Compare requested, processing and
[current serials](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L802-L838)
through the eventual commit. Record client size for both drag and button
maximize. A matching monitor size cannot rule out a client inset error.

## Which surface holds the pixels?

A software **window_surface** carries painted bits. A **client_surface**
can host a GL drawable or Vulkan presentation target. The **wayland_surface**
holds driver window state and the Wayland role. Multiple HWNDs may share
one top-level host. Count their content surfaces separately.

| Path | Source checkpoints in order | Evidence to collect |
| --- | --- | --- |
| Software window | [Dirty bounds and flush](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/dce.c#L617-L649) → [damage and SHM copy](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window_surface.c#L371-L456) → [configure, attach and commit](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L840-L866) | Dirty region, reused buffer, copied area and whether configuration allowed a commit. Include a small partial repaint after resize. |
| Local OpenGL window | [Drawable selection](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L2327-L2365) → [EGL window creation](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/opengl.c#L71-L115) → [WGL swap](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L3317-L3342) → [driver flush and swap](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/opengl.c#L129-L151) | Virtual vs monitor size, pending EGL resize, frame ID and displayed bounds. A memory pbuffer takes a different branch. |
| Vulkan window | [Win32 surface](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/vulkan.c#L1539-L1572) → [Wayland surface binding](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/vulkan.c#L40-L58) → [queue present](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/vulkan.c#L2045-L2084) | Log each swapchain's extent and result as well as the queue result. Identify native Vulkan, DXVK or vkd3d-proton separately. |

**Ordering matters.** [opengl_drawable_swap](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L452-L457)
updates the client before invoking the driver. The Wayland GL swap calls client_surface_present
before eglSwapBuffers and returns TRUE without propagating its result.
The Vulkan path calls client_surface_update before the host queue present,
then client_surface_present before checking the per-chain failure.
[client_surface_present](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L428-L450) itself refreshes
the attached client. Counting these callbacks can double-count geometry
updates and cannot establish successful display.

## Where GL and Vulkan share behavior

1. [Reuse](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L490-L532) matches unused client
   surfaces by HWND, format and raw mode. Track the surface generation
   through hide, destruction and reuse. One HWND can outlive a drawable.
2. [Rectangle conversion](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L333-L374) chooses a
   present rectangle or maps the client into the root, scales it and
   offsets relative to the top-level **visible** origin. Record all three
   rectangles before subtracting borders or applying a second scale.
3. [Driver update](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L1271-L1313)
   checks visibility and attaches or detaches. [Attachment](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L1412-L1457)
   creates a desynchronized subsurface when the top-level HWND changes,
   [sets position, stacking and viewport destination](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L772-L801)
   and commits the parent. A destination controls size. Cropping requires
   checking the source region too. Check the [protocol rules](rendering.md)
   for synchronized ancestors.
4. [set_client_surface](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L810-L837)
   changes the selected client for an HWND and detaches the old one.
   Distinguish two clients competing for one HWND from two sibling HWNDs
   with the wrong stacking order. Repeat with the old producer still active.
5. [WindowPosChanged](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L434-L488) can
   use an owner hint for an unmanaged window with a surface. win32u can
   derive that hint from a nearby window when GW_OWNER is absent. Log both.
   [Role selection](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L179-L207) and
   [owned subsurface placement](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L839-L884)
   are separate from client placement. Test a menu extending past the owner.

## Remote OpenGL handoff

The default Wayland window drawable bypasses this route. Check the
[framebuffer selection conditions](integration-risks.md) first.
For the [framebuffer swapchain path](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L967-L1003),
check the producer PID, target HWND PID and root HWND PID. The
[remote creation helper](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/d3dkmt.c#L2215-L2246) declines
when both windows belong to the caller. It sends WM_WINE_SWAPCHAIN_CREATE
to the root with SMTO_ABORTIFHUNG and a 100 ms timeout. A blocked host
can therefore affect creation before any frame is queued.

[Image acquisition and queueing](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/d3dkmt.c#L2250-L2315)
can involve a CPU wait. Queueing posts WM_WINE_SWAPCHAIN_PRESENT with a
global handle and image index. The helper returns success without checking
the post result. Follow the [receiver](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/message.c#L2266-L2274)
to [present_opengl_swapchain](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L3945-L3985).
Match the same image through lookup, blit, drawable swap and release.
[Failed acquisition](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L1019-L1031)
warns and can leave no image to queue. With a valid index,
[glFlush precedes queueing](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L1103-L1108).
This alone cannot establish GPU completion. Check implicit synchronization
and compare producer and receiver markers before proposing a forced wait.
Separate the time before pickup from the time until release. An old blue
frame can survive a stopped producer. Require a changing marker on a
requested redraw. Check idle lazy mode separately.

This is a candidate path for a cross-process view. Confirm these messages
before attributing WebView symptoms to it. A shutdown delay alone does
not identify a blocked image or a specific lock.

## Lock order and the release boundary

In vanilla the present path holds win32u/window.c surfaces_lock across driver callbacks.
Those callbacks can [acquire win_data_mutex](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L112-L133).
In the other direction both the role replacement above and the
[fractional scale callback](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L229-L263)
can call [update_client_surfaces](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L375-L394)
while holding window data. A recursive mutex still blocks another thread.

The released [v3 patch](../../patches/winewayland-client-subsurface-zorder.patch)
already addresses that inversion, parent surface replacement and client
order. Use the [recorded stack and churn results](../patches/winewayland-client-subsurface-zorder.md)
as controls. When comparing candidate changes, ask whether they reintroduce
either lock order, use a stale parent after releasing a lock or restack
on each present. Review the [foreign cursor change](../patches/win32u-cursor-foreign-process.md)
separately. Sharing a process boundary does not make cursor lookup part
of the GL handoff.

Other active baseline changes to review alongside v3 include
[ancestor visibility](../patches/server-restore-ancestor-visibility.md),
[child topmost handling](../patches/win32u-child-topmost-ignore.md),
[input attachment](../patches/server-input-attachment-components.md) and
[mouse movement on show/hide](../patches/server-mousemove-on-show-hide.md).
Keep these fixed in matched comparisons. The [series](../../patches/series)
is the complete release inventory at the release tag.
