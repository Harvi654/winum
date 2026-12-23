# What to test before combining the Wayland patches

[Source map](wine-11.23.md) · [Matrix](wayland.md) · [Evidence](evidence.md)

Second review of 72e12fe. Source observations below are pinned to vanilla
Wine 11.23 unless a release patch or PR revision is named. The [Home trace](remote-order.md) records 34 missing local lookups.
The [paired K1 probes](remote-order.md#paired-k1-observation) subsequently
showed a visible difference in synthetic GL scenes. Attribution to live
CAD, other rendering paths and IME behavior remains open.

## 1. Remote GL and sibling order (K1, V1, V2, S3, S4)

The [inventory](inventory.md) distinguishes release plus B01 from the
AutoCAD stack, which already carries A01 for foreign children. Keep
these as separate controls when interpreting the K1 prediction.

**Source.** [The driver](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/opengl.c#L207-L216)
supplies its own surface creation callback. On the ordinary window path
[win32u](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L2354-L2367) wraps the drawable in a
framebuffer only for non-raw modeset emulation when the drawable is not
already a framebuffer. [EmulateModeset defaults off](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/sysparams.c#L168).
The normal Wayland GL path therefore bypasses this remote transport.
Record actual framebuffer selection and message traffic per view.

Distinguish two lookups. A producer without the root's process-local
window data [cannot attach](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L1429-L1446)
its client to that root. The root process can instead present for a
foreign child but lack that child's driver data. The [PR trace](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-current-client-surface/README.md)
reports this second case. The [v3 restack loop](../../patches/winewayland-client-subsurface-zorder.patch)
skips a missing child record. A [new subsurface](https://wayland.freedesktop.org/docs/html/apa.html#protocol-spec-wl_subsurface)
starts above existing siblings. Restacking only known clients can leave
an untracked surface above a menu. Also, a bulk update can reattach an
older client independently of the one selected by set_client_surface.

**First isolate [single-surface K1](remote-order.md).** Then compare vanilla, 11.23-2 and 11.23-2 plus the PR's
gl-other-process candidate. For attribution also compare a matched base
with neither change, v3 only, remote GL only and both where applicable.
Use a GL child with a partially overlapping Vulkan sibling and an owned
menu. Alternate sibling order, keep the lower producer drawing, recreate
the parent and repeat with a local GL child. Record HWND, producer and
root PIDs, selected client, parent generation, placement requests and
visible markers. A correct order across all transitions with the foreign
child accounted for would challenge K1. The existing frametest alone
does not create this full scene.

**Boundaries.** For a foreign root the reviewed Vulkan path shares the
failed attachment and [early return](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L1287-L1300).
No equivalent GL handoff was identified here. Test local and remote
Vulkan separately, including DXVK and vkd3d-proton where active.
[Three DirectComposition device factories](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/dcomp/device.c#L28-L47)
return E_NOTIMPL. Trace actual fallback selection before attributing a
blank view to that result.

## 2. Software content above GPU children (V3, S5–S7)

**Source.** The [server](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/server/window.c#L1396-L1470) handles pixel
format children in region calculations. The [driver clip callback](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window_surface.c#L217-L221)
is empty. Reordering clients above a shared parent cannot by itself lift
part of that parent's bitmap above an opaque child. An independently
composed popup has different constraints. Vanilla sets a [viewport source](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L627-L633)
on the window path. Client reconfiguration sets destination and position
without a corresponding source crop.

**Experiment.** Measure a partially overlapping GDI sibling above and
below GL, then Vulkan, on Windows first. Compare overlap pixels, clicks,
uncovered area and source markers after parent shrink with and without
redraw. Identify the actual backing surface. A separate overlay surface
or a correctly clipped GPU region would change the prediction.

[Role selection](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L179-L209) checks
layered_attribs_set for layered windows. [Global alpha](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L1620-L1628)
uses an optional alpha modifier. Test per-pixel alpha, constant opacity
and input transparency separately. Compare a managed dialog with an
unmanaged owned menu. The driver C sources contain no xdg_popup creation
or xdg_toplevel_set_parent call. Capture actual roles and focus behavior.

## 3. Lock ordering and progress (V4, S1, S2)

**Source.** With text-input-v3 active and the matching focused HWND,
[IME rectangle update](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_text_input.c#L238-L255)
holds text_input.mutex while obtaining win_data_mutex. In the reverse
direction [WindowPosChanged](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L449-L462)
can hold window data while [surface destruction](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/wayland_surface.c#L338-L353)
locks text input. This pair differs from the client update inversion
addressed by v3.

**Experiment.** In one process, maintain focused IME updates on one GUI
thread while a second destroys and recreates a different top-level surface.
Check both paths actually ran. Compare with IME inactive and with a
single thread. Require a watchdog and both wait edges in one interval
before calling a deadlock. Missing IME activity is INCOMPLETE. Hiding
alone may leave the surface alive. No link to the earlier DIM hang is proven.

Two file-local locks share a name. The client list uses win32u/window.c
surfaces_lock. [Software list flushing](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/dce.c#L759-L775)
holds win32u/dce.c surfaces_lock while an individual flush can
[wait for buffer release](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window_surface.c#L175-L190).
Separately, [image acquisition](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/d3dkmt.c#L2275-L2288)
can reach a [wait without a timeout](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/d3dkmt.c#L1964-L1996).
The creation timeout does not bound either wait. Trace buffer availability,
queue pickup and image release separately.

## 4. Covered producer (S8)

**Hypothesis.** Hiding a surface may stall a throttled producer. Compare
partial cover, full cover, detach, reveal and destruction under EGL swap
interval 1 and Vulkan FIFO. Track swap entry/return, callback requests,
buffer releases and the first fresh visible frame. Allow suspended idle
rendering. Check forward progress on reveal and bounded shutdown even
when callbacks are withheld. Compare with a continuously visible control.

## 5. Maximize and scale (V5)

**Source.** The normal [SW_MAXIMIZE branch](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L4873-L4886)
consults get_min_max_info and hence WM_GETMINMAXINFO. A compositor
configure can change WS_MAXIMIZE directly and use raw positioning.
SWP_NOSENDCHANGING suppresses WM_WINDOWPOSCHANGING, while
[WM_NCCALCSIZE](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/window.c#L3878-L3908)
still depends on sizing and frame flags. [Zero state](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/window.c#L512-L523)
discards size hints. [Monitor initialization](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/winewayland.drv/display.c#L213-L219)
copies monitor bounds into the work area.

**Experiment.** Compare message order, work area, returned client bounds
and settled geometry for both maximize paths, ordinary captions and
custom frames, then fullscreen. A matched client rectangle with different
pixels moves the next check to clipping and damage. In user32 and win32u
the search for the two named child DPI messages found only spy labels.
Verify delivery with a Per-Monitor v2 probe.

## Review criteria

Account for each visible client in HWND order across processes. Check
one selected producer per replaceable client slot, allowing separate
overlays. Bind attachments to the current parent generation. Audit lock
order across callbacks and ensure hidden producers can resume or exit.
These are proposed checks for this integration, not universal Windows
rules. Record negative controls and unresolved cases per build.
