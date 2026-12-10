# Cross review of Wayland client subsurface stacking v2

**2026-12-09 · Verdict: both v1 P1 findings are closed in the reviewed
paths. Keep v2 outside `patches/series` pending the P2 findings and
comparable native Wayland L2.** The new churn result reproduces the
baseline orphan fault and provides direct evidence for v2 on Weston.

Reviewed candidate `6efac66` and trial `72f4bbe` against Wine 11.23 with
the full winum series. I read the full v2 patch, the changes to the test
and runner, the v2 README and patch page, and the original review. Patch
line numbers below refer to [the reviewed v2 revision][patch]. The scope
is the v2 changes and the open findings from v1.

## P1 · Closed from v1

- **Live client proxy lifetime.** Both create and hide/detach pass through
  `wayland_client_surface_attach()` with `win_data_mutex` held. The
  restack uses that same mutex for its entire request sequence. The final
  client destructor still has a direct `wl_subsurface_destroy()` outside
  the explicit mutex wrapper (`wayland_surface.c:1242–1255` in Wine
  11.23). I found no reachable restack reference at that fallback: the
  registered-client path clears `data->client_surface` and detaches under
  the mutex before freeing it, and an already removed data entry cannot
  be found by the restack. The invariant is that discoverable proxies
  are protected. [Client attach][attach] [Restack][restack]
- **Old parent generations.** The owned-window role setup requires the
  owner HWND and ID to match before reusing a subsurface. Its independent
  repaint validates `owner_id` before positioning and no longer stacks.
  The owner sweep only issues `place_above` for client and owned proxies
  with matching parent identity. This closes the v1 request against the
  wrong parent. The stale popup can stay invisible until its next
  `WindowPosChanged`, which is when this design recreates it. The churn
  case exercises a role change and repaint. It checks protocol safety
  and progress, while popup visibility and order on KDE remain open.
  [Role and position changes][owner] [Restack][restack]

The two direct `win_data_mutex` → `surfaces_lock` paths from the first
review are also closed. Fractional-scale handling now releases the
mutex before updating client surfaces. Role replacement destroys the
previous driver surface without calling `update_client_surfaces()`
under that mutex and relies on win32u's update after the driver call.
I found no new reverse edge in the restack paths, where HWND queries
precede the driver mutex and Wayland requests run under it. The author's
local 3/4 baseline deadlock and clean v2 churn runs support the fix. I
did not repeat the runtime measurements. [Fractional scale][scale]
[Role replacement][role]

## P2 · Fix before promotion

### The owner can acknowledge a stacking change before the popup role is published

`WAYLAND_WindowPosChanged()` bumps the global serial before it takes
`win_data_mutex` and updates the driver state. On another thread an
owner's present can snapshot and restack in that gap. It stamps the new
serial while the popup is still absent or attached to the old owner.
`wayland_surface_make_subsurface()` then creates the new proxy without
bumping the serial. The post-unlock owner restack sees an already applied
serial and returns. Since a new subsurface starts on top, a popup created
or reattached below a sibling can stay above it across later presents.
A clean compositor connection would give no indication of this ordering
failure. Popup membership can also change on a role transition without
one of the three position flags that currently dirty the order.

Publish the invalidation after the role and owner changes, while holding
`win_data_mutex`, then arrange the affected owner's restack after unlock.
The churn case raises, moves and repaints popups, but its errors-only
checker does not assert their final relative order. Add an order check
for popup recreation concurrent with an owner present. [Role setup][owner]
[Invalidation and owner restack][dirty] [Apply][restack]

### The apply guard cannot identify every obsolete tree snapshot

V2 correctly rejects a changed top-level surface ID, a same or newer
applied serial, and a missing popup list. It can still apply an obsolete
snapshot if the global serial advanced during enumeration but nobody has
applied the newer generation yet. The code only compares against the
surface's last **applied** serial. After such an apply, the next update
can fix the order. The current commit can still leave an idle surface
with the old order. Check that the sampled generation is still current
at apply, with invalidations published under the same mutex as the
Wayland state changes.

The iterative walk correctly rejects a parent that is no longer on the
active preorder path. A reparent to a parent that is still on that path
can pass, since parent lookups are separate from the HWND snapshot. For
example, take preorder `[A, child-of-A, B]` and then observe the child as
an immediate child of the root. The accepted tree treats it as a sibling
between A and B even though the original snapshot contains no such sibling
position. This does not bypass the Wayland parent-ID check or reintroduce
the protocol failure. It can still give the wrong painter order. The
README should describe the detectable inconsistency, or the implementation
should tie both ancestry and order to one generation. I compiled the
extracted C routine with stubbed HWND queries. It matched a reference on
1,000 stable trees and a 4,000-deep chain, rejected the off-path parent,
and accepted the mixed snapshot above. [Traversal][order] [Apply][restack]

### Native Wayland L2 remains inconclusive

The fresh Weston instance per test unit isolates the failures. The
compositor's `view_list_needs_rebuild` assertion still affected four of
six baseline Wayland units and three of six candidate units. The reported
`user32.i386.win` `test_SC_SIZE` delta compares a baseline that lost its
compositor with a candidate that retained it. It cannot establish a v2
regression or clear the native L2 gate. The existing compare step also
masks comparator errors and does not encode per-unit compositor health
in the unit summary. Retain the inconclusive status and run a paired
comparison on a compositor configuration that survives each unit, or
record an explicit incomplete result for any unit with a compositor exit.
This also corrects the native Wayland L2 coverage described in my v1
review. [Runner][runner] [Paired CI comparison][l2]

## P3 · Scope and test hygiene

- Steady presents hit the serial check. Global churn still dirties every
  root and the dirty pass still makes per-descendant parent queries.
  V2 removes the recursive O(depth) client stack and the quadratic walk.
  Actual AutoCAD invalidation frequency remains unmeasured. [Traversal][order]
  [Candidate README](README.md)
- The parser now fails on a recognized invalid stacking request or a
  Wayland error, and the churn runner counts a dead compositor as a
  failure when `CHURN_CHECK=1`. The stack cases still ignore
  `WESTON_ENDED`, and churn can exit zero even if no presents succeeded.
  Require a live compositor for the stack cases and enough successful
  churn activity to exercise the intended path. In the actual candidate
  run the program completed 383 steps with 2,741 presents and zero present
  or acquire errors. The churn repro reuses one render-finished semaphore
  after waiting on the submit fence. That fence proves rendering completed,
  but does not prove that the presentation engine consumed the semaphore.
  Tie its reuse to swapchain image reacquisition or presentation completion
  so failures on other Vulkan implementations remain diagnosable.
  [Runner][runner] [Churn source][churn]
- The branch tracks a generated `wl-stack.cpython-313.pyc` under
  `__pycache__`. Keep the Python source as the test deliverable and clean
  up the generated artifact under the repository rules. The candidate
  README also repeats the CI L3 sentence. [Candidate README](README.md)

## Verification

- `--fuzz=0` dry run passed on official Wine 11.23 plus the full winum
  series. The candidate patch matches both the build revision and the
  paired trial revision by SHA-256. [L0 48222530332][l0] succeeded.
  Shell syntax and Python compilation passed for the L3 tools.
- [48232135746][l2] reports zero new failures in 56 X11 units. The native
  Wayland results are inconclusive as described above. The Weston L3
  stack cases were `A/A/A` baseline and `A/B/B` candidate. In baseline
  churn the trace contains `place_above` on an orphaned subsurface, and
  Weston separately aborts on the `sub->parent` assertion in
  `subsurface_set_position`. Candidate churn completed, with no invalid
  stacking request or protocol error reported by the checker. That is
  separate from the Weston assertion in the native unit tests.
- KDE, AutoCAD and Inventor L4 are pending in the reviewed record.

[patch]: https://github.com/Harvi654/winum/blob/6efac66/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch
[scale]: https://github.com/Harvi654/winum/blob/6efac66/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L62-L82
[owner]: https://github.com/Harvi654/winum/blob/6efac66/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L100-L166
[attach]: https://github.com/Harvi654/winum/blob/6efac66/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L167-L246
[role]: https://github.com/Harvi654/winum/blob/6efac66/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L321-L335
[order]: https://github.com/Harvi654/winum/blob/6efac66/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L352-L415
[restack]: https://github.com/Harvi654/winum/blob/6efac66/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L424-L497
[dirty]: https://github.com/Harvi654/winum/blob/6efac66/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L502-L527
[runner]: https://github.com/Harvi654/winum/blob/6efac66/scripts/test-wayland-zorder.sh
[churn]: https://github.com/Harvi654/winum/blob/6efac66/docs/wine-repro/winewayland-cad/present-churn-vk.c
[l0]: https://github.com/Harvi654/winum/actions/runs/48222530332
[l2]: https://github.com/Harvi654/winum/actions/runs/48232135746
