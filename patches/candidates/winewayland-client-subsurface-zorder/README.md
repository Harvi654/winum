# winewayland: client subsurfaces in the Win32 z-order

Promoted 2026-12-10: v3 is `patches/winewayland-client-subsurface-zorder.patch` in `patches/series` (the same file; this directory keeps the candidate history). Final review: [`cross-review-ci-gate-final-2026-12-10.md`](cross-review-ci-gate-final-2026-12-10.md). Version: **v3** (2026-12-09,
after Codex's second review, [`cross-review-v2-2026-12-09.md`](cross-review-v2-2026-12-09.md);
first review: [`cross-review-2026-12-09.md`](cross-review-2026-12-09.md)).
Page: [`docs/patches/winewayland-client-subsurface-zorder.md`](../../../docs/patches/winewayland-client-subsurface-zorder.md).
Investigation: [`docs/wine-repro/winewayland-cad/`](https://github.com/Harvi654/winum/blob/topic/winewayland-cad/docs/wine-repro/winewayland-cad/README.md)
(on `topic/winewayland-cad`), issue 6 and its handoff `HANDOFF-zorder.md`.

## What it fixes

Under Wine's Wayland driver a Vulkan (or OpenGL) child window is shown
through its own `wl_subsurface` of the toplevel window's surface (the
"client surface"). `wayland_surface_reconfigure_client()` placed every
client subsurface directly above the toplevel's surface - below all the
other client subsurfaces - on every reconfigure, and win32u reconfigures
on every present. The stacking followed the order of the last presents,
not the windows' z-order.

`present-stack-vk` (child A red, child B with the same rectangle and its
own swap chain), measured 2026-12-09:

| B placed | Windows 10 | winewayland, vanilla 11.23-2 trial | with the candidate (v1 to v3) |
|---|---|---|---|
| created after A (below A in the z-order) | A | A | A |
| `raise`: `SetWindowPos(B, HWND_TOP)` | **B** | A | B |
| `nested`: B a child of A | **B** | A | B |

The candidate column comes from the automated L3 below (protocol stream,
headless Weston and KWin) and, for v2 and v3, from the maintainer's L3 on KDE
Plasma 6 (colour seen).

AutoCAD 2027 presents its orbit into a new child window over the drawing
view, and under winewayland showed no intermediate frame (issue 6).

Since v2 it also removes two faults the first review pointed at, which
exist in vanilla Wine 11.23 too (`present-churn-vk`, below):

- **Deadlock.** A window whose surface changes role (toplevel <->
  subsurface) called win32u's `update_client_surfaces()` with the driver's
  `win_data_mutex` held, while a thread presenting with Vulkan holds
  win32u's `surfaces_lock` and waits for that mutex. Vanilla hung in 3 of
  4 runs (stacks: `update_client_surfaces` from `WAYLAND_WindowPosChanged`
  against `wayland_win_data_get` from `client_surface_present`). The
  fractional-scale handler did the same.
- **Requests on an orphaned subsurface.** An owned window kept the
  subsurface of its owner's previous surface when the owner got a new one
  (`wayland_surface_make_subsurface()` returned early for the same owner
  HWND); its next reconfigure sent `set_position` and `place_above` on it.
  Weston 13 and 15 abort (`subsurface_set_position: Assertion
  'sub->parent' failed`) and Wine exits. KWin (5.27, virtual backend)
  ends the client's connection with `wl_subsurface@41 ... error 0: "no
  parent"` (vanilla, 3 of 3 local runs) - the message of AutoCAD's issue
  1. With v2 the AutoCAD log on KDE showed no protocol error (L4 below).

## What the patch does (v3)

- `wayland_surface_reconfigure_client()` only positions the subsurface;
  it no longer stacks it.
- `wayland_restack_client_surfaces(toplevel)` (window.c) takes one
  `NtUserBuildHwndList(0, toplevel, TRUE, ...)` snapshot of the window
  tree (siblings top first, each followed by its descendants) and the
  parents from `NtUserGetAncestor(GA_PARENT)`, and walks it without
  recursion into painter's order (siblings bottom first, each window
  before its own children). A parent that is not on the current path
  means the tree changed while it was read: nothing is applied and the
  next update tries again. Under the win_data mutex it then places every
  client subsurface of the toplevel above the previous one, the lowest
  above the toplevel's surface, and the subsurfaces of owned windows
  (`owner_hwnd == toplevel`) above the topmost client subsurface, bottom
  first in the top-level z-order, and commits the toplevel surface.
- **Stacking generation.** A global counter, raised **with the win_data
  mutex held and after the change** whenever the z-order or the set of
  client or owned subsurfaces of a toplevel may have changed:
  `WAYLAND_WindowPosChanged()` without `SWP_NOZORDER` or with show/hide
  (after its surface and role changes), `wayland_surface_make_subsurface()`
  when it makes a new owned subsurface, `wayland_client_surface_attach()`
  when it makes or destroys a client subsurface, `set_client_surface()`
  for a new client surface. Whoever raises it restacks the toplevel
  concerned after releasing the mutex: `WAYLAND_WindowPosChanged()` the
  owner or root when the generation changed under its lock,
  `set_client_surface()` the toplevel, and win32u's client surface update
  after `WindowPosChanged` (`wayland_client_surface_update()`).
- **Applying a snapshot.** A toplevel restacks when the generation differs
  from the one it was last stacked for. The window lists are read before
  the mutex is taken; under the mutex they are applied only if the
  generation is still the one they were read in and the toplevel still
  has the same surface. Otherwise they are read again, up to four times;
  after that the next update does it (the toplevel stays marked).
- Client subsurfaces are created, positioned, stacked and destroyed only
  under the win_data mutex (`wayland_win_data_lock()` in
  `wayland_client_surface_attach()`).
- Each `wayland_surface` gets an `id` (a 32-bit counter); client and
  owned subsurfaces record the id of the surface they were made for.
  One made for an earlier surface is never positioned or stacked; a
  client subsurface is made again on its next attach, an owned window's
  on its next `WindowPosChanged`.
- An owned window's own reconfigure only positions its subsurface; a new
  subsurface starts above its siblings, and its z-order is set by the
  owner's restack that follows.
- `update_client_surfaces()` is no longer called with the win_data
  mutex held (role change in `wayland_win_data_create_wayland_surface()`,
  `wp_fractional_scale_handle_scale()`).

### Snapshot and tree changes (second review, P2)

The window lists come from win32u and the wineserver, outside the
driver's mutex, so a list can mix the tree before and after a change
(for example a window reparented while the list is read: the walk
accepts it if its new parent is on the current path, and the window is
stacked as if it were a sibling there). Such a list is applied only if
no generation was raised between reading it and applying it. The
change it caught half-way reaches the driver later as a
`WindowPosChanged` (`NtUserSetParent()`, z-order changes, show and hide
all go through `set_window_pos()`), which raises the generation under
the mutex and restacks the root again, so the mixed order lasts until
that call at most. Ancestry and order are not read in one generation of
the wineserver's tree; the driver has no such generation to read.

## Validation

| Level | Status |
|---|---|
| L0 | v1: passed, [run 48206291192](https://github.com/Harvi654/winum/actions/runs/48206291192). v2: passed, [run 48222530332](https://github.com/Harvi654/winum/actions/runs/48222530332). Trial series + candidate, both architectures, `--fuzz=0`. v3: passed, [run 48250110677](https://github.com/Harvi654/winum/actions/runs/48250110677). v3 applies with `--fuzz=0` to vanilla 11.23 and to the trial series; winewayland.drv compiled locally (x86_64, no warnings). |
| L1 | none: no Windows counterpart for the Wayland driver; Windows behaviour from `present-stack-vk auto` (see the table). |
| L2 | X11 (user32, win32u under Xvfb; the patch is not exercised there): v1 [run 48208057422](https://github.com/Harvi654/winum/actions/runs/48208057422) and v2 [run 48232135746](https://github.com/Harvi654/winum/actions/runs/48232135746), 56 units, no regression. Wayland units (`user32:win`, `user32:msg`, `win32u:win32u`, both architectures): **inconclusive** for v1 and v2 - Weston 15.0.1 aborted on its own assertion (`view_list_needs_rebuild`, surface-state.c) in 4 of 6 baseline and 3 of 6 candidate units of the v2 run, and during the units of the v1 run in both variants; the one difference (`user32.i386.win`, `test_SC_SIZE`) pairs a baseline without a compositor with a candidate that kept one. Since v3 the paired units run under KWin's virtual backend, a unit whose compositor ended is listed as incomplete, and the comparison fails the job on a regression. v3 under KWin 6.8.4 (virtual backend), [run 48260188357](https://github.com/Harvi654/winum/actions/runs/48260188357): 6 units, no regression; `win32u.c:792` and `:848` (default IME context list) pass with the candidate on both architectures, on x86_64 only in the earlier [run 48250112208](https://github.com/Harvi654/winum/actions/runs/48250112208), so they are timing, not the patch. In run 48250112208 the baseline `user32.x86_64.msg` timed out and the checks it never reached (key messages with `wParam` VK_PROCESSKEY, which the i386 baseline also fails) were counted as new failures; since then a unit that finishes only with the series is listed as incomplete. X11 in run 48260188357: 56 units, no regression (`user32.i386.input` `input.c:6399` passed once, timing). Tightened gate (after the third review), [run 48402233981](https://github.com/Harvi654/winum/actions/runs/48402233981), green: X11 56 units no regression; Wayland: the two `win32u` units compared with no regression (`win32u.c:792`/`:848` listed as known flaky), the four `user32` units advisory because neither side's main process finishes them; L3 baseline A, A, A and `no parent` / `sub->parent`, candidate A, B, B and 12 of 12 popup rounds in order under KWin and Weston; 36 gate self-test cases pass. After the gate review, [run 48418695725](https://github.com/Harvi654/winum/actions/runs/48418695725), green with exact locations and the launcher-named main process: X11 56 units no regression; both `win32u` pairs finished by their main process (summary with the launcher's process ID) and equal, no known-flaky change this time; the four `user32` units advisory; L3 as before (baseline A, A, A and `no parent` / `sub->parent`; candidate A, B, B and rounds 1 to 12 in order under KWin and Weston); 44 self-test cases pass. With the main-process exit check (follow-up review), [run 48432337991](https://github.com/Harvi654/winum/actions/runs/48432337991), green: X11 56 units no regression; both `win32u` pairs finished (launcher PID on the summary, `winum-main-exit: 4` on both sides) and equal; the `user32` units' main processes exit with 1 without a summary on both sides (advisory); L3 baseline A, A, A and `no parent` / `sub->parent`, candidate A, B, B and rounds 1 to 12 in order under KWin and Weston, after which Weston aborted by itself (reported INCOMPLETE, not a failure); 47 self-test cases pass. |
| L3 | **Automated** (`scripts/test-wayland-zorder.sh`, lavapipe). `present-stack-vk`: vanilla A/A/A, v1 to v3 A/B/B, Weston 13 and 15 and KWin 5.27. `present-churn-vk`: vanilla hangs (lock inversion, 3 of 4 local runs) or ends the connection on a request from an orphaned subsurface (Weston aborts; KWin `no parent`, 3 of 3); v2 and v3 no invalid request (v2: 9 local runs, CI run 48232135746 383 steps, 2741 presents). Popup order after recreation (new in v3, 12 to 60 rounds per run): every round in order for v2 (4 local runs, Weston 13) and v3 (6 local runs, Weston 13 and KWin 5.27); with 20 ms added between the generation raise and the win_data mutex in `WAYLAND_WindowPosChanged()` (test build only), v2 left P1 above P2 in 15 of 30 rounds (all rounds where it belongs below) and v3 had 30 of 30 in order. **Maintainer**, v2, KDE Plasma 6 Wayland, trial build 48222530332: `present-stack-vk` manual A, raise B, nested B (A again after B is removed), as on Windows; `present-drag-vk child layered` keeps updating (110, 60, 52 `UpdateLayeredWindow` calls per drag). CI v3 (runs 48250112208 and 48260188357, KWin 6.8.4 and Weston 15.0.1): `present-stack-vk` baseline A, A, A and v3 A, B, B under both compositors in both runs; `present-churn-vk` baseline: KWin ends the connection with `wl_subsurface` error `no parent` and Weston aborts on `sub->parent`, after a `place_above` from an orphaned subsurface (both runs); v3: 3437 to 3463 presents, no invalid request, popup order 11 of 11 and 12 of 12 in order under each compositor; in the first run Weston then aborted on its own `view_list_needs_rebuild` assertion (since the second run such a run is reported as incomplete; KWin is the gate). **Maintainer**, v3, KDE Plasma 6 Wayland, build 48250110677: `present-stack-vk` manual A, raise B, nested B (A again after B is removed), as on Windows; `present-drag-vk child layered` keeps updating (6 to 93 `UpdateLayeredWindow` calls per drag, 10 drags). |
| L4 | **Maintainer**, v2, KDE Plasma 6 Wayland, prefix `acad-wl`, AutoCAD 2027.1.1, DirectX 12 (vkd3d-proton): orbit and zoom work (issue 6), dynamic input (circle, line) without flicker, a second drawing opens and switching works (issues 1, 2), drawing as fluent as on Windows, the Open dialog draws normally; no `protocol error`, `no parent` or `wl_subsurface` line in the log. Not this patch: the command line's translucent copy in the middle of the screen after clicking into it and the application menu (A) opening in the middle (owned popup placement, issue 9). Observed in v2 without a paired comparison: the Start page is all white (was grey); Delete with a selected line activates the command line and erases nothing (issue 10). Inventor was tested with v3 below. **Maintainer**, v3 (build 48250110677), same setup (KDE Plasma 6 Wayland, `acad-wl`, AutoCAD 2027.1.1, DirectX 12): orbit, zoom, dynamic input on and off, coordinates without flicker, switching drawings, save, open and close work; `grep` for `protocol error` and `no parent` finds nothing. Not this patch: the command line sometimes shows in the middle of the screen (e.g. at Save As) before it settles (owned popup placement, issue 9); the Start page is grey as on the baseline and the cursor disappears over it (WebView2). **Maintainer**, v3, Inventor 2027 (build 48250110677, copy `inv-wl-zorder` of a fresh 2027 prefix, Graphics=wayland, KDE Plasma 6), DirectX 11 and 12: orbit works. Seen with both builds, compared with the baseline 07e6450 on the same copy (DirectX 12), so not from this patch: empty Home page, the Extrude dialog in the middle of the screen and gone after a click, the yellow sketch point jumping at the value boxes, the left panel without a resize handle, a white band around the window (DirectX 12), Frame Analysis not redrawing the UI on DirectX 12 (DirectX 11 fine); on DirectX 11 the window does not maximise to the whole desktop (no baseline comparison on DirectX 11). No `protocol error`, `no parent` or `wl_subsurface` line in either log. No regression found. |
| Cross review | v1: Codex, hold (two P1 blockers, [review](cross-review-2026-12-09.md)). v2: Codex, P1 closed, hold for P2 ([review](cross-review-v2-2026-12-09.md)). v3: Codex, no P1 left in the production paths, hold until the CI gate tells incomplete coverage from a pass and the maintainer's v3 KDE L3/L4 pass ([review](cross-review-v3-2026-12-09.md)); the gate was tightened without a patch change (below). |

## Answers to the CI gate review (patch unchanged)

Reviews: [cross-review-ci-gate-2026-12-09.md](cross-review-ci-gate-2026-12-09.md), [follow-up](cross-review-ci-gate-follow-up-2026-12-10.md).

| Review point | Change |
|---|---|
| P2 the moved-line pairing can consume an unlisted failure | known flaky locations are taken out before any pairing, and with `--require-complete` (the Wayland gate, identical test sources on both sides) no pairing is done: exact locations are compared. Self-test: a vanished `:792` with a new `:900`, and two unrelated locations, both fail. |
| P2 a child summary can pass as the main process's | the runner starts each unit through `unit-launch.exe` (`docs/wine-repro/winewayland-cad/unit-launch.c`), which starts the test suspended and writes `winum-main-pid: XXXX` first; `summarize` marks a unit finished only when a summary carries that process ID, and the gate counts no unit as finished without the line. The exit-status heuristic stays for other workflows as a diagnostic. Self-test: a child summary with one failure and the parent's `exit=1` is not finished. |
| Follow-up (1284d81): a clean main summary followed by a timeout (124) or a kill (137) passed | `unit-launch.exe` writes `winum-main-exit: N` after the main process has exited; a unit finishes on the gate only with that line, a status equal to the main summary's failure count, and the same status from the shell. Self-tests: summary then exit 124 or 137 is not finished, and the pair keeps the gate at exit 2. |
| P3 round identity | numbered order lines must name each round 1..N exactly once; twelve copies of round 1, or a round out of range, fail. |

The self-test has 47 cases.

## Answers to the third review (CI gate, patch unchanged)

At the third review the gate checks ran without Wine via
`scripts/selftest-zorder-gate.sh` (then 36 synthetic cases, run by the compare
job before the comparison), including each case of the review.

| Review point | Change |
|---|---|
| P2 KWin comparison passes with a candidate-only compositor loss, a baseline timeout, a missing candidate unit or two timeouts | `compare-tests.py` returns 2 (not a pass) for any incomplete pair; the Wayland comparison runs with `--require-complete --expect-units` (the six units and architectures), which also makes incomplete a unit that finishes only with the series, a unit neither side finishes and a unit missing on either side. The series' failures of an incomplete pair are listed as evidence. A regression still returns 1. |
| P2 Weston discards failures seen before its abort | the verdict of each step is in `scripts/lib/zorder-verdict.sh`: a `FAIL` line, a wrong stack or popup order, an order check without a single pair, an invalid request or a protocol error fail the step even when the compositor ended later; only what the end left unobserved (B's frame, order rounds, presents, the exit status) becomes incomplete, and only with `COMP_END_INCOMPLETE=1` (Weston). |
| P2 `set_position` on an orphaned subsurface not recognised | `wl-stack.py` marks the subsurfaces of a destroyed parent surface; a `set_position`, `place_above` or `place_below` on one is invalid (exit 3). The vanilla KWin trace is now flagged at the request, before the compositor's `no parent` error. |
| Found while re-running the gate | the `user32` units `win` and `msg` never finish under vanilla winewayland: on both sides the main process ends with exit 1 before its summary (`msg`: libwayland rejects `wp_pointer_warp_v1.warp_pointer` with a null surface); only the summaries of their child processes were in the logs, which the comparison took for a finished unit. A unit now counts as finished only when the last summary has the most checks and its failure count is the exit status; with `--require-complete` the four `user32` units are advisory (compared where possible, listed when not comparable, never a pass by themselves) and the two `win32u` units hold the gate. The `user32` suites are fully compared under X11. The popup order lines are numbered so that a missing round is named; that showed the cause of the missing rounds (one or two of 12 in three CI runs): the C runtime wrote `churn-order: ` and the numbers separately and Wayland debug lines of other threads landed in between, so each line is now one `WriteFile`. |
| Known flaky lines | `win32u.c:792` and `win32u.c:848` (`NtUserBuildHimcList`, default IME contexts) failed only in vanilla or only with the candidate, on both architectures, in runs 48250112208, 48260188357, 48320669346, 48338999513 and 48388803549; the patch does not touch IME contexts. They are passed with `--known-flaky`: a change there is listed, not counted, and every other location still counts. |
| P2 any positive number of order checks accepted | `--rounds N` (12 in the runner): fewer checks is exit 4 (incomplete when the compositor ended, a failure otherwise), more is a failure. |

## Answers to the second review (v3)

| Review point | v3 |
|---|---|
| P2 owner stacked before the popup role is published | the generation is raised under the win_data mutex after the role and owner changes (`WAYLAND_WindowPosChanged()`, `wayland_surface_make_subsurface()`), and `WAYLAND_WindowPosChanged()` restacks the owner after unlock when the generation changed under its lock; a popup that changes role or owner without a z-order flag is covered by the new-subsurface raise |
| P2 order check for popup recreation | `present-churn-vk` ends with order rounds (P1 made a managed window and a subsurface again, below or above P2, while the child presents) and `wl-stack.py --order` checks each round; it catches v2 with an added delay (above) |
| P2 obsolete snapshot applied | applied only in the generation it was read in (not only when newer than the applied one); re-read up to four times |
| P2 ancestry and order not from one generation | described above ("Snapshot and tree changes"): a mixed list can be applied only before the driver hears of the change, which then restacks again |
| P2 native Wayland L2 | paired units under `kwin_wayland --virtual` (KDE is the target); a unit whose compositor ended is incomplete; comparison errors and regressions fail the compare job (no longer masked); a unit that finishes only with the series (baseline timeout) is incomplete too; Weston keeps the L3 cases without units, and a Weston that aborts by itself after no invalid request is reported as incomplete (`COMP_END_INCOMPLETE=1`). Results: run 48260188357, no regression |
| P3 tracked bytecode | `__pycache__/*.pyc` removed from git (`git rm --cached`, all eight tracked files of the branch, seven of them from `main`), `.gitignore` added |
| P3 duplicate sentence | removed (L3 row) |
| P3 stack cases without a compositor | with `EXPECT` set, a stack case whose compositor ended fails (in the Weston step: incomplete, when the client sent no invalid request) |
| P3 churn without presents | `CHURN_CHECK=1` needs at least `CHURN_MIN_PRESENTS` (200) successful presents |
| P3 semaphore reuse | one render-finished semaphore per swap chain image, used again only after its image was acquired again |

## Answers to the first review (v2)

| Review point | v2 |
|---|---|
| P1 proxy destroyed while a restack uses it | all creation, use and destruction under the win_data mutex |
| P1 owned subsurface of an old owner surface | `owner_id` checked in `make_subsurface` (made again) and in `reconfigure_subsurface` (not touched); owned windows no longer `place_above` on their own reconfigure |
| P2 role-change lock inversion | `update_client_surfaces()` no longer called under the mutex (it deadlocked vanilla too) |
| P2 stale or inconsistent snapshot | dropped under the mutex; v3 tightened it (above) |
| P2 popup-to-popup order on repaint | an owned window's reconfigure only positions; z-order changes restack the owner from `WindowPosChanged` |
| P2 global serial, recursion | iterative O(n) walk (4000-deep chain checked); the generation stays global (see open points) |
| P3 parser and runner | non-sibling requests and compositor errors fail `wl-stack.py` (exit 3); a failing reproducer fails the runner; `present-churn-vk` added |

## Rebuild and rerun

- Trial build: "Run workflow" of *Build Wine* on
  `test-run/winum-11.23-2-wayland-zorder-trial` (patches/series there has
  the candidate appended).
- L2/L3: a push to that branch, or "Run workflow" of
  *Compare the winewayland client subsurface z-order candidate*.
- Locally, against a built Wine tree:
  `bash scripts/test-wayland-zorder.sh <wine build dir> <outdir>` with
  `weston` or `kwin`, lavapipe, MinGW and the Vulkan headers installed
  (`COMPOSITOR=weston|kwin`, `VKINC` = directory with `vulkan/`,
  `EXPECT="A B B"`, `CHURN_CHECK=1`, `WAYLAND_UNITS=-` without units).

## Open points

- The stacking generation is global: after a z-order change anywhere in
  the process, each toplevel with client surfaces restacks once on its
  next update (two window-list requests, one parent lookup per
  descendant, a commit), and a restack is read again when the generation
  moves meanwhile. How often AutoCAD raises it during an orbit is not
  measured.
- A client surface that win32u moved to its unused list stays
  `data->client_surface` until it is replaced or detached and is
  restacked as such; older client surfaces of the same window that are
  not `data->client_surface` keep their place.
- Surface ids are a 32-bit counter; a wrap to an id still in use would
  need about 4 billion surfaces.
- Owned popups of AutoCAD (command line strip, application menu) are
  placed in the middle of the screen (issue 9): placement, not stacking;
  not addressed here.
