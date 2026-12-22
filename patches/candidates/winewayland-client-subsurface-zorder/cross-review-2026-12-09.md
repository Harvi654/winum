# Cross review of Wayland client subsurface stacking

**2026-12-09 · Verdict: hold outside `patches/series`.** The patch fixes the
three measured arrangements in CI. The restack can still race Wayland proxy
destruction, and the changed owned-window path can send an invalid stacking
request. Both can end the Wayland connection. These are source findings.

Reviewed `d2e6ec0`. I read the full candidate patch, README, patch page,
CI workflow, protocol checker and test runner. For the CAD investigation I
read the requested sections and the layered-window measurements. I traced
the relevant Wine 11.23 `winewayland.drv` and `win32u` paths against the full
winum series. Candidate line numbers point to [the reviewed patch][patch].

## P1 · Blockers

### Restack and popup anchoring race destruction of the client subsurface proxy

`wayland_client_surface_update()` calls `wayland_client_surface_attach(...,
NULL, NULL)` when the window is hidden. That branch destroys the
`wl_subsurface` and clears the proxy and parent fields without taking
`win_data_mutex`. The failed positive-attach path can do the same after
releasing its inner data lock. Updates are serialized by win32u's
`surfaces_lock`, but `set_client_surface()` also calls restack from Vulkan
surface creation and the OpenGL setup path, which need not hold that lock.
The restack can hold `win_data_mutex`, see a matching non-null proxy, and
race a hidden-window detach before actually marshalling
`wl_subsurface_place_above`. The popup-anchor helper also reads these fields
under `win_data_mutex`, which leaves the same gap. The checks can be stale
before the Wayland request, even with a matching surface ID. Serialize
proxy destruction and replacement with all users of the proxy. The
existing lock order also needs to allow that serialization. [Detach][attach]
[Restack][restack] [Popup anchor][popup]

The `wayland_win_data` and `wayland_surface` may be freed or replaced between
the two lookups, but the first lookup leaks no pointer across the gap. The
second re-resolves the HWND and the nested lookups use the same recursive
mutex, so `below` and `top_client_hwnd` do not by themselves create a stale
C pointer. Under the normal registered-client lifetime path, detachment
clears `data->client_surface` under the mutex before the client is freed.
The uncovered race above is about the subordinate Wayland proxy and its
attachment fields while the client remains live.

### The popup's own reconfigure bypasses the parent-generation check

`wayland_restack_client_surfaces()` filters owned subsurfaces by `owner_id`,
but `wayland_surface_reconfigure_subsurface()` accepts any live surface for
`owner_hwnd`. `wayland_surface_make_subsurface()` also still returns early
when the same owner HWND has a different surface instance (Wine 11.23
`wayland_surface.c:465`). When an owner is recreated, the popup's old proxy
can survive with its old or destroyed parent. Its next reconfigure can use
an anchor verified against the **new** owner generation and call
`place_above` on the **old** popup generation. If the cached top client
fails validation, the fallback to `owner_data->client_surface` also omits
the sibling checks. Wayland requires a live parent and a sibling or that
parent as the target. An invalid request is fatal to the connection.
Validate the popup's actual parent as well as the anchor, and recreate its
subsurface when the owner generation changes. The pre-existing orphan
problem is documented, but the new popup anchor still crosses that path.
[Popup reconfigure][popup] [Owned restack][restack]

## P2 · Fix before promotion

### The new restack does not eliminate the existing role-change lock inversion

The regular `WAYLAND_WindowPosChanged` return releases the driver mutex
before win32u takes `surfaces_lock` in `update_client_surfaces()`
(`win32u/window.c:2525–2528`). Both new call sites normally build their
HWND lists without holding `win_data_mutex`. `NtUserBuildHwndList` makes a
server request, and the local `NtUserGetAncestor(GA_PARENT)` path briefly
uses win32u's window lookup lock. The apply phase takes the recursive driver
mutex without calling those functions. I found no new direct reverse edge
on that normal path.

There is a pre-existing exceptional path. While holding `win_data_mutex`,
`WAYLAND_WindowPosChanged` can change the role through
`wayland_win_data_create_wayland_surface()`, which calls
`update_client_surfaces()` under that mutex (`winewayland.drv/window.c:193–200`).
A presenting thread can already take `surfaces_lock` first and then wait
for `win_data_mutex`. The driver clears `data->wayland_surface` before
its nested update, so the restack normally returns early for this root and
does not enumerate under the outer mutex. The existing inversion is still
reachable before that check. The new path extends time under
`surfaces_lock`, and adding more coverage to `win_data_mutex` for proxy
lifetime must preserve a consistent order. A paired test that recreates a
surface role while another thread presents would cover this transition.
[Restack preflight][restack]

### An older or inconsistent snapshot can overwrite the current stacking

The parent and serial are checked before enumeration, and the apply phase
can store that old serial after a newer restack already ran. For example,
a surface-creation restack can pause after its snapshot, a present can
publish a newer order, then the creation thread can apply the obsolete
order to the still-live sibling proxies. A later update will notice the
outdated serial. A window that stops presenting at this point can remain
incorrectly stacked. A change to the top-level surface ID between the two
lookups similarly allows applying a snapshot from its predecessor to its
replacement. Reject stale work under the apply lock, including work for a
replaced top-level surface.

`build_painter_order()` gets a recursive HWND preorder in one request,
then reads each parent independently. On a stable tree the reversal yields
the right order. If a parent disappeared or moved out of the active stack,
the code promotes the entry to root depth. That preserves bounded array
indices and visits each input once, but it can raise the wrong branch. For
example, an early listed child of the top sibling can move under a lower
sibling, get treated as a root child, and be drawn above the wrong windows.
The Wayland parent ID validates protocol siblinghood only and can still be
valid in this case. Reject an inconsistent tree or use one snapshot that
carries both preorder and ancestry. Allocation failure for the popup list
should also leave the result dirty, since the current code stamps the pass
as complete after stacking clients alone. [Traversal][order] [Apply][restack]

### Popup-to-popup order can be changed by repainting, with no owner restack scheduled

The main sweep puts matching direct owned subsurfaces over all client
subsurfaces when it sees the whole set. An owned window's independent
reconfigure places it immediately above the highest client. With two
sibling popups this sends the popup being repainted below the other one,
even if Win32 puts it above. The next owner's client update only corrects
this if the owner's serial is dirty. A geometry or alpha update can keep
`SWP_NOZORDER`, and an owned window's position update is rooted at that
window, so a dirty owner may also wait indefinitely if idle. This affects
overlapping popup pairs. For the `present-drag-vk layered` topology, the
second popup is owned by the strip, so with valid parent links its subtree
rides above the drawing as a unit. That topology was not validated with
this candidate, and the direct-sibling tests do not establish that
AutoCAD's command line and dynamic input behave. Preserve sibling order
when only positioning a popup and invalidate or restack the actual owner
when popup membership or order changes. [Popup reconfigure][popup] [Owned restack][restack]

### A dirty pass remains global and can be repeated on each frame

Both Vulkan updates reach the serial check. On a stable surface they do
not rebuild the tree. The baseline positioning commit still exists per
attach/update. A `SetWindowPos` without `SWP_NOZORDER`, show/hide, client
reattach or alternating clients for the same HWND can invalidate on every
frame. A single busy window dirties other roots in the process. Plain
`UpdateLayeredWindow` starts with `SWP_NOZORDER`
(`win32u/window.c:2725–2729`), so the logged 60 Hz layer updates alone do
not establish 60 Hz serial churn. The dirty-path cost is two window-list
queries, one ancestry lookup per descendant, a scan of all top-level
windows and a commit and flush. The current L3 counts requests in small
static cases and does not measure AutoCAD's dirty-frame frequency.

The recursive append consumes O(depth) stack and scans suffixes in
O(n²) time on a long single-child chain, in the thread doing the present
or change. There is no local recursion bound. Wine's server also recurses
while it collects descendants, which does not bound the client's stack.
Use an iterative traversal that visits each subtree once, and verify
steady, z-order-dirty and deep-tree cases. I ran the extracted C append
against 1,000 generated stable trees and another 1,000 fallback depth
sequences. Stable order matched a reference traversal and each fallback
sequence emitted each input exactly once. That check did not run the live
HWND queries or concurrency paths. [Traversal][order] [Invalidation][dirty]

## P3 · Evidence and documentation

- The `wl-stack.py` check reports a non-sibling request as a note and
  continues. The runner records a nonzero reproducer exit in `.out` but
  only the parser determines the L3 result. An expected stack seen before
  a later protocol error can therefore produce a green test. Make both
  conditions fail the check. The reported cases still establish the
  intended order at the parser's checkpoint. [Runner][runner] [Parser][parser]
- The README's claim that unused surfaces are never restacked is too
  broad. `use_window_client_surface(FALSE)` moves the surface to win32u's
  unused list without clearing the driver's `data->client_surface`.
  A cached surface can still be selected until replacement or detachment.
  The 32-bit IDs are also monotonic modulo wrap, rather than literally
  never reused. [Candidate README](README.md) [Apply][restack]
- The architecture resembles public neutron-wine's two-phase approach,
  generation-based reuse and owned-at-top placement. The implementations
  differ in how they obtain order and identify siblings. This candidate
  consumes `NtUserBuildHwndList` preorder, reconstructs depths and tags
  parent generations. The compared neutron-wine patches walk the tree and
  cache both the walk and driver-side selections. I found no distinctive
  copied function or passage after comparing these public patches with the
  candidate and Wine 11.23. This is a bounded similarity check, not proof
  of provenance. [Owned mirror][neutron-owned] [Order cache][neutron-cache]

## Verification

- Verified a `--fuzz=0` dry run against official Wine 11.23 plus the full
  winum series. The candidate patch matches both CI revisions by SHA-256.
  Trial [L0 48206291192](https://github.com/Harvi654/winum/actions/runs/48206291192)
  succeeded. Shell syntax and Python compilation passed for the L3 tools.
- [48208057422](https://github.com/Harvi654/winum/actions/runs/48208057422)
  compared 56 X11 units and six native Wayland units with zero new
  failures. Its Weston traces reproduced `A/A/A` baseline and `A/B/B`
  candidate, matching the author's local L3 and the measured Windows
  order. The workflow summary was checked directly, since the compare
  step masks the comparator's exit status. I did not repeat the runtime
  test. The KDE popup, surface-recreation and CAD trials remain open in
  the reviewed record.

[patch]: https://github.com/Harvi654/winum/blob/d2e6ec0/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch
[attach]: https://github.com/Harvi654/winum/blob/d2e6ec0/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L148-L189
[popup]: https://github.com/Harvi654/winum/blob/d2e6ec0/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L94-L147
[order]: https://github.com/Harvi654/winum/blob/d2e6ec0/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L250-L317
[restack]: https://github.com/Harvi654/winum/blob/d2e6ec0/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L326-L396
[dirty]: https://github.com/Harvi654/winum/blob/d2e6ec0/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L401-L438
[runner]: ../../../scripts/test-wayland-zorder.sh
[parser]: ../../../docs/wine-repro/winewayland-cad/wl-stack.py
[neutron-owned]: https://github.com/Nico-LaFoucate/neutron-wine/blob/8f1807dea59122f783f53a708a1a5f22dbe86e43/patches/neutron-zzzzzzzzzzr-winewayland-owned-zorder-mirror.mypatch
[neutron-cache]: https://github.com/Nico-LaFoucate/neutron-wine/blob/8f1807dea59122f783f53a708a1a5f22dbe86e43/patches/neutron-zzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-winewayland-zorder-reuse.mypatch
