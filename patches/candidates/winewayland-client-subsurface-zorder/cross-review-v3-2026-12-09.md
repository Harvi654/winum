# Cross review of Wayland client subsurface stacking v3

**2026-12-09 · Verdict: the production changes answer the v2 findings.
Keep the candidate outside `patches/series` until the native Wayland CI
gate distinguishes incomplete coverage from a pass, and the maintainer's
v3 KDE L3/L4 are recorded.** I found no remaining P1 in the reviewed
production paths.

Reviewed `dbfdc20`, including patch revision `ddce8ad` and tooling change
`8f70bca`, against Wine 11.23 plus the full winum series. I read the full
production patch, the v3 README and previous review, the comparator,
runner, trace checker, and the changed churn and workflow paths. Trial
`b0e34b6` carries the same Git blob as [the reviewed candidate][patch].

## P1 · Prior findings remain closed

Discoverable client proxies are manipulated under `win_data_mutex`.
The parent IDs still guard client attachment, owned-window positioning
and both restack passes. The two reverse acquisitions removed in v2
remain absent. No new foreign-thread or lifetime dependency was added.
[Parent guards][owner] [Client attach][attach]

## P2 · CI can accept a hidden regression

### The required KWin comparison succeeds with missing or incomplete units

`compare-tests.py` marks a compositor exit on **either** side incomplete,
then ignores that unit when choosing its exit code. This masks a
candidate-only compositor crash even when the baseline completed.
The baseline-timeout change correctly identifies a unit with no valid
comparison, but it also skips a completed candidate's failure lines
without causing a retry or withholding a green gate. The same comparator
can accept a baseline-only unit and two timeouts. Its return code travels
to the workflow correctly. Its definition of success is the problem.

I exercised the checked-in comparator with synthetic summary files.
Candidate-only compositor loss, a baseline timeout with an assertion
failure in the completed candidate, a missing candidate unit, and two
timeouts all returned 0. A completed pair with a new candidate assertion
returned 1. Keep the baseline timeout classified as incomplete, and have
the required KWin comparison return a distinct non-passing status until
all expected pairs are comparable. Preserve candidate-only compositor
loss and candidate failure details as evidence. Verify the expected units
and architectures, not just the presence of a result JSON file.
[Comparator][compare] [Workflow gate][ci]

### Advisory Weston can discard failures observed before its exit

When `COMP_END_INCOMPLETE=1`, the stack branch resets the parser's result
to 0 if the protocol-only pass succeeds, including when the first pass
saw the wrong stack. The churn branch can bypass a failing order check,
`FAIL` or a nonzero reproducer exit on the same condition. The absence
of a parser-recognized error cannot establish that the compositor ended
independently. The parser also records `set_position` without checking
whether the subsurface still has a parent. I passed it a synthetic trace
that destroys a parent and then positions its surviving subsurface. It
returned 0 with and without `--order`. A previously observed order or
protocol failure should survive a later compositor exit. Only checks
left unobserved by the exit should become incomplete.

The order parser also accepts any positive number of good checks. The
earlier job observed 11 checks for 12 requested rounds. The final job
observed all 12 on both compositors. Require the number of requested
rounds in a complete candidate run. KWin does not enable the Weston
override. This finding limits future negative detection and does not
invalidate the complete results from `48260188357`.
[Weston handling][runner] [Trace checker][parser]

## P3 · Remaining production and validation limits

- **V2 popup publication and snapshot findings are addressed.** The
  subsurface is bound and its owner recorded before the generation is
  raised under the driver mutex. `WAYLAND_WindowPosChanged()` detects
  that change while still locked and schedules the affected owner after
  unlock. A simultaneous present therefore sees the role and generation
  together. Apply checks the current generation and parent ID under the
  same lock. I confirmed the four-attempt bound. The original ancestry
  and order queries remain distinct from the server mutation, so a
  transient mixed view is possible before the driver receives its
  notification. Four failed reads can also leave a root dirty until the
  next update. These limits are documented. The author's injected-delay
  comparison was 15/30 wrong for v2 and 0/30 for v3. I did not repeat it.
  [Role and generation][owner] [Snapshot apply][apply] [Owner notification][notify]
- **The repro changes cover the intended cases.** The render-finished
  semaphore is indexed by the acquired swapchain image and is reused
  after reacquisition. The KWin runner enforces the 200-present floor and
  a live compositor for the stack cases. The tracked Python bytecode was
  removed. Shell syntax and Python compilation checks passed.
  [Churn source][churn] [Runner][runner]

## Verified results

- [L0 48250110677][l0] finished successfully. A local `--fuzz=0` dry run
  applied all three files to official Wine 11.23 plus the full series.
- [48260188357][l2] reports 56 X11 units and six KWin virtual-backend
  Wayland units, zero regressions and zero incomplete units. The baseline
  stack was `A/A/A` and the candidate `A/B/B` on each compositor. Baseline
  churn hit KWin `no parent` and the Weston `sub->parent` assertion.
  Candidate churn completed 3,441 presents under KWin and 3,448 under
  Weston. Each observed 12 correct popup orders and reported no invalid
  request. I verified the CI logs and did not rerun Wine locally.
- [48250112208][earlier] is a separate, incomplete comparison. Its
  baseline KWin unit timed out, and candidate Weston aborted with its
  view-list assertion after 11 observed order checks. Neither result
  supersedes the completed comparison above. The maintainer's recorded
  KDE and AutoCAD v2 results do not cover v3. KDE v3 L3 and the AutoCAD
  and Inventor L4 remain pending in the reviewed record.

[patch]: https://github.com/Harvi654/winum/blob/dbfdc20/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch
[owner]: https://github.com/Harvi654/winum/blob/dbfdc20/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L114-L188
[attach]: https://github.com/Harvi654/winum/blob/dbfdc20/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L189-L268
[apply]: https://github.com/Harvi654/winum/blob/dbfdc20/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L455-L549
[notify]: https://github.com/Harvi654/winum/blob/dbfdc20/patches/candidates/winewayland-client-subsurface-zorder/winewayland-client-subsurface-zorder.patch#L555-L588
[compare]: https://github.com/Harvi654/winum/blob/dbfdc20/scripts/compare-tests.py#L94-L159
[ci]: https://github.com/Harvi654/winum/blob/dbfdc20/.github/workflows/test-winewayland-client-subsurface-zorder.yml#L102-L117
[runner]: https://github.com/Harvi654/winum/blob/dbfdc20/scripts/test-wayland-zorder.sh#L124-L200
[parser]: https://github.com/Harvi654/winum/blob/dbfdc20/docs/wine-repro/winewayland-cad/wl-stack.py#L113-L165
[churn]: https://github.com/Harvi654/winum/blob/dbfdc20/docs/wine-repro/winewayland-cad/present-churn-vk.c
[l0]: https://github.com/Harvi654/winum/actions/runs/48250110677
[l2]: https://github.com/Harvi654/winum/actions/runs/48260188357
[earlier]: https://github.com/Harvi654/winum/actions/runs/48250112208
