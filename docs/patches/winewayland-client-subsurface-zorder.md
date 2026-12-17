# winewayland-client-subsurface-zorder.patch

<!-- winum-test: l3-only: the Wayland driver has no Windows counterpart; Windows behaviour measured with present-stack-vk, reproducer and protocol check in docs/wine-repro/winewayland-cad; Windows 10 reference A/B/B from a dual boot, 2026-12-09 (maintainer decision 2026-12-10) -->

*Status page. Levels as in winum's AGENTS.md. "Not recorded" means no result was written down, not that the check failed.*

- **DLL:** `winewayland.drv`
- **Origin:** written for winum, 2026-12-09 (Claude), from the AutoCAD
  2027 investigation on Wayland
- **In winum:** `patches/winewayland-client-subsurface-zorder.patch`, in
  the z-order topic series and the [11.23-2 collection](https://github.com/Harvi654/winum/blob/144ea4e5aedb584794ced4f9b818ab5baf76158a/docs/patches/winewayland-client-subsurface-zorder.md)
  (history in `patches/candidates/winewayland-client-subsurface-zorder/`)

## Problem as the user saw it

AutoCAD 2027 with DirectX 12 (vkd3d-proton) under Wine's Wayland driver,
KDE Plasma 6: an orbit (Shift + middle button drag) shows no intermediate
frames; the view jumps to the final position after the release. The earlier Inventor
orbit symptom did not reproduce on the matched 11.23-2 baseline or v3.

## Cause

During the orbit AutoCAD creates a child window over the drawing view
and presents the orbit into a new swap chain on it. winewayland shows a
child window's Vulkan or OpenGL output through a *client surface*, a
`wl_subsurface` of the toplevel window's `wl_surface`.
`wayland_surface_reconfigure_client()` (`dlls/winewayland.drv/wayland_surface.c`)
called `wl_subsurface_place_above(client, toplevel surface)` on every
reconfigure, and win32u reconfigures client surfaces on every present
(`client_surface_update()` and `client_surface_present()` in
`dlls/win32u/window.c`, from `win32u_vkQueuePresentKHR`). Placed above its
parent, a subsurface goes below all its siblings, so the client
subsurfaces were stacked by the order of their last presents, not by the
windows' z-order. The orbit frames reached the compositor (40 buffers
during one orbit) under the drawing view's subsurface, which kept its last
frame. Owned windows (popups) were placed above the owner's own client
surface only (`wayland_surface_reconfigure_subsurface()`).

Upstream Wine master (`00bebd7f54`, 2026-12-08) has the same code.

## The fix in plain words

The client subsurfaces of a toplevel window are stacked like Windows
paints the windows: bottom sibling first, each window below its own
children, the lowest directly above the toplevel window's surface. The
subsurfaces of windows owned by the toplevel go above the topmost client
subsurface. This is redone only when something that can change the order
happened (a z-order change, a window shown or hidden, a client or popup
subsurface created or removed); on other presents it costs a lock and a
compare. Such a change is announced (a counter is raised) while the
driver's window-data lock is held and after the change is made, and the
window concerned is restacked once the lock is free. The window list is
read from win32u before the lock is taken and used only if nothing was
announced in between; otherwise it is read again.

Two faults of vanilla Wine 11.23 that lie on the same paths are removed
(v2, found with `present-churn-vk` after the cross review): the driver no
longer asks win32u to update client surfaces while it holds its
window-data lock (a thread presenting with Vulkan takes the locks in the
other order; vanilla hung), and a subsurface made for an earlier surface
of its parent window is never used again but made anew (a request on it
ends the Wayland connection - probably AutoCAD's issue 1).

## Wine test

None: winewayland has no test suite and no Windows counterpart. The
Windows behaviour is measured with `present-stack-vk auto` (dual boot,
Windows 10, the maintainer's exception for Vulkan child-window tests,
2026-12-08). The Wine side is checked with the same program in two ways:
on the maintainer's KDE desktop (manual, colour seen), and automatically
under a headless Weston with lavapipe, where `wl-stack.py` replays the
subsurface requests of the `WAYLAND_DEBUG` stream
(`scripts/test-wayland-zorder.sh`).

| B placed | Windows 10 | winewayland vanilla | candidate |
|---|---|---|---|
| created after A (below it) | A | A | A |
| `raise` (HWND_TOP) | B | A | B |
| `nested` (child of A) | B | A | B |

## How it was found

```bash
WINEDEBUG=+timestamp,trace+waylanddrv,trace+fps WAYLAND_DEBUG=1 wine acad.exe 2> orbit.log
```

[CAD measurements and reproducers](https://github.com/Harvi654/winum/blob/topic/winewayland-cad/docs/wine-repro/winewayland-cad/README.md) on `topic/winewayland-cad`
include `present-gaps.py` and `wl-stack.py`. The [remote ordering
trial](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md) is separate. This patch does not implement ancestor clipping.

## Validation

| Level | Result | Date |
| --- | --- | --- |
| L0 | v1: trial series (winum-11.23-2 trial) + candidate, both architectures, `--fuzz=0`: [run 48206291192](https://github.com/Harvi654/winum/actions/runs/48206291192), passed; binary SHA-256 `0a444f79...ecd51c6183b`. v2: passed, [run 48222530332](https://github.com/Harvi654/winum/actions/runs/48222530332). v3: passed, [run 48250110677](https://github.com/Harvi654/winum/actions/runs/48250110677) | 2026-12-09 |
| L1 | none (`l3-only`, reason above) | - |
| L2 | X11 (user32, win32u under Xvfb, 56 units; the patch is not exercised there): v1 [run 48208057422](https://github.com/Harvi654/winum/actions/runs/48208057422) and v2 [run 48232135746](https://github.com/Harvi654/winum/actions/runs/48232135746), no regression. Wayland units (`user32:win`, `user32:msg`, `win32u:win32u`, both architectures): v1 and v2 **inconclusive** - Weston 15.0.1 aborted on its own assertion (`view_list_needs_rebuild`) in 4 of 6 baseline and 3 of 6 candidate units of the v2 run and during the units of the v1 run; the single difference (`user32.i386.win` `test_SC_SIZE`) pairs a baseline without a compositor with a candidate that kept one. v3 under KWin 6.8.4 (virtual backend), [run 48260188357](https://github.com/Harvi654/winum/actions/runs/48260188357): 6 units, no regression; `win32u.c:792` and `:848` (default IME context list) pass with the candidate on both architectures, on x86_64 only in the earlier [run 48250112208](https://github.com/Harvi654/winum/actions/runs/48250112208), so they are timing, not the patch. In run 48250112208 the baseline `user32.x86_64.msg` timed out and the checks it never reached (key messages with `wParam` VK_PROCESSKEY, which the i386 baseline also fails) were counted as new failures; since then a unit that finishes only with the series is listed as incomplete. X11 in run 48260188357: 56 units, no regression (`user32.i386.input` `input.c:6399` passed once, timing). Tightened gate (after the third review), [run 48402233981](https://github.com/Harvi654/winum/actions/runs/48402233981), green: X11 56 units no regression; Wayland: the two `win32u` units compared with no regression (`win32u.c:792`/`:848` listed as known flaky), the four `user32` units advisory because neither side's main process finishes them; L3 baseline A, A, A and `no parent` / `sub->parent`, candidate A, B, B and 12 of 12 popup rounds in order under KWin and Weston; 36 gate self-test cases pass. After the gate review, [run 48418695725](https://github.com/Harvi654/winum/actions/runs/48418695725), green with exact locations and the launcher-named main process: X11 56 units no regression; both `win32u` pairs finished by their main process (summary with the launcher's process ID) and equal, no known-flaky change this time; the four `user32` units advisory; L3 as before (baseline A, A, A and `no parent` / `sub->parent`; candidate A, B, B and rounds 1 to 12 in order under KWin and Weston); 44 self-test cases pass. With the main-process exit check (follow-up review), [run 48432337991](https://github.com/Harvi654/winum/actions/runs/48432337991), green: X11 56 units no regression; both `win32u` pairs finished (launcher PID on the summary, `winum-main-exit: 4` on both sides) and equal; the `user32` units' main processes exit with 1 without a summary on both sides (advisory); L3 baseline A, A, A and `no parent` / `sub->parent`, candidate A, B, B and rounds 1 to 12 in order under KWin and Weston, after which Weston aborted by itself (reported INCOMPLETE, not a failure); 47 self-test cases pass. | 2026-12-09 |
| L3 | Automated (lavapipe; Weston 13 and 15, KWin 5.27): `present-stack-vk` vanilla A, A, A; v1 to v3 A, B, B (Windows: A, B, B); 8-10 `place_above` per run instead of 37-39. `present-churn-vk`: vanilla and v1 hang (lock inversion) or lose the connection on a request from an orphaned subsurface (Weston aborts; KWin `no parent`); v2 and v3 no invalid request (CI v2: 383 steps, 2741 presents). Popup order after recreation (v3 test): v2 and v3 in order; with 20 ms added before the lock in `WAYLAND_WindowPosChanged()` (test build only) v2 wrong in 15 of 30 rounds, v3 30 of 30 in order. Maintainer, v2, KDE Plasma 6, trial build 48222530332: `present-stack-vk` manual A, raise B, nested B, as on Windows; `present-drag-vk child layered` keeps updating. CI v3 (runs 48250112208 and 48260188357, KWin 6.8.4 and Weston 15.0.1): `present-stack-vk` baseline A, A, A and v3 A, B, B under both compositors in both runs; `present-churn-vk` baseline: KWin ends the connection with `wl_subsurface` error `no parent` and Weston aborts on `sub->parent`, after a `place_above` from an orphaned subsurface (both runs); v3: 3437 to 3463 presents, no invalid request, popup order 11 of 11 and 12 of 12 in order under each compositor; in the first run Weston then aborted on its own `view_list_needs_rebuild` assertion (since the second run such a run is reported as incomplete; KWin is the gate). Maintainer, v3, KDE Plasma 6 Wayland, build 48250110677: `present-stack-vk` manual A, raise B, nested B (A again after B is removed), as on Windows; `present-drag-vk child layered` keeps updating (6 to 93 `UpdateLayeredWindow` calls per drag, 10 drags). | 2026-12-09 |
| L4 | Maintainer, v2, KDE Plasma 6, AutoCAD 2027.1.1, DirectX 12 (vkd3d-proton), prefix `acad-wl`: orbit and zoom work, dynamic input without flicker, second drawing opens and switching works, as fluent as on Windows, Open dialog normal; no `protocol error`/`no parent` in the log. Seen, not from this patch: the command line's copy and the application menu in the middle of the screen (popup placement, issue 9); in v2 without a paired comparison, Start was white and Delete did not erase a selected line. Inventor was tested with v3 below. Maintainer, v3 (build 48250110677), same setup (KDE Plasma 6 Wayland, `acad-wl`, AutoCAD 2027.1.1, DirectX 12): orbit, zoom, dynamic input on and off, coordinates without flicker, switching drawings, save, open and close work; `grep` for `protocol error` and `no parent` finds nothing. Not this patch: the command line sometimes shows in the middle of the screen (e.g. at Save As) before it settles (owned popup placement, issue 9); the Start page is grey as on the baseline and the cursor disappears over it (WebView2). Maintainer, v3, Inventor 2027 (build 48250110677, copy `inv-wl-zorder` of a fresh 2027 prefix, Graphics=wayland, KDE Plasma 6), DirectX 11 and 12: orbit works. Seen with both builds, compared with the baseline 07e6450 on the same copy (DirectX 12), so not from this patch: empty Home page, the Extrude dialog in the middle of the screen and gone after a click, the yellow sketch point jumping at the value boxes, the left panel without a resize handle, a white band around the window (DirectX 12), Frame Analysis not redrawing the UI on DirectX 12 (DirectX 11 fine); on DirectX 11 the window does not maximise to the whole desktop (no baseline comparison on DirectX 11). No `protocol error`, `no parent` or `wl_subsurface` line in either log. No regression found. | 2026-12-09 |
| Cross review | v1: Codex, hold - two blockers ([review](../../patches/candidates/winewayland-client-subsurface-zorder/cross-review-2026-12-09.md)). v2: Codex, blockers closed, hold for P2 ([review](../../patches/candidates/winewayland-client-subsurface-zorder/cross-review-v2-2026-12-09.md)). v3: Codex, no P1 left, hold for the CI gate and the maintainer's v3 L3/L4 ([review](../../patches/candidates/winewayland-client-subsurface-zorder/cross-review-v3-2026-12-09.md)); the gate was tightened without a patch change (candidate README) CI gate: two follow-up reviews closed, final review without a blocker ([review](../../patches/candidates/winewayland-client-subsurface-zorder/cross-review-ci-gate-final-2026-12-10.md)) | 2026-12-10 |

## Open points

- The stacking generation is global: after a z-order change anywhere in
  the process each toplevel with client surfaces restacks once on its
  next update; the frequency during an AutoCAD orbit is not measured.
- A window list that caught a tree change half-way can be applied until
  the driver hears of the change (candidate README, "Snapshot and tree
  changes").
- Client surfaces that win32u keeps unused stay where they are, or are
  restacked as the window's client surface until replaced. Drawing
  switches worked in v2 and v3. The logs do not isolate this mechanism.
- AutoCAD's issue 1 (`wl_subsurface ... no parent`): reproduced on KWin
  with vanilla and `present-churn-vk`; absent from the v2 and v3 AutoCAD KDE logs.

## Notes for a Wine bug report

Under the Wayland driver, a window with a Vulkan swap chain whose child
window (or a sibling raised with `SetWindowPos(HWND_TOP)`) also presents
with Vulkan: Windows shows the child (or the raised sibling) on top; Wine
shows the window that presented last at the bottom, so the child stays
hidden. Steps: `present-stack-vk.exe manual raise` / `manual nested`
(public source in this repository), press Space: Windows shows green and
blue over red, Wine keeps red. Cause in words: the driver places each
client subsurface directly above the toplevel surface on every present.

Two more reports, same driver, found while testing (`present-churn-vk`,
public): (1) a window whose surface changes between a managed toplevel and
a subsurface, while a child window presents with Vulkan from another
thread, can deadlock the process - the driver calls win32u's
`update_client_surfaces()` holding its window-data lock, the presenting
thread holds win32u's surfaces lock and waits for that lock; (2) an
owned popup whose owner's surface was made again keeps its subsurface of
the destroyed surface and sends `set_position`/`place_above` on it, which
ends the connection (Weston aborts, KWin reports `no parent`).
Under KWin the second one gives exactly `wl_subsurface@41: error 0: no
parent` with `present-churn-vk` on vanilla Wine.

## History

- v1 (2026-12-09): first version.
- v2 (2026-12-09): after Codex's cross review - client subsurfaces made,
  used and destroyed under the win_data mutex; owned subsurfaces of an
  earlier owner surface made again and never used; owned windows
  restacked with their owner instead of placed on their own reconfigure;
  stale or inconsistent snapshots dropped; iterative tree walk; no
  `update_client_surfaces()` under the mutex (deadlock in vanilla too).
- v3 (2026-12-09): after Codex's second review - the stacking generation
  is raised under the mutex after role and owner changes, the owner is
  restacked after unlock when it changed, and a window-list snapshot is
  applied only in the generation it was read in; tests check the order
  of recreated popups, use KWin for the paired Wayland units, and mark
  units whose compositor ended as incomplete.
- v3, CI gate (2026-12-09): after Codex's third review, without a
  patch change - incomplete Wayland pairs keep the comparison from
  passing, failures seen before a compositor abort are kept, requests on
  orphaned subsurfaces and missing order rounds are detected; synthetic
  self-test of the gate.
- 2026-12-10: Codex's gate reviews closed (exact failure locations, the
  launcher-named main process and its exit), maintainer L4 in AutoCAD and
  Inventor, final review without a blocker; v3 unchanged, added to
  `patches/series`.
