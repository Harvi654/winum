# Follow-up review of the Wayland z-order CI gate

**2026-12-10 · Verdict: the three findings from `f3766b5` are closed.
Keep the candidate outside `patches/series` until the required gate
rejects a failed exit after the main summary and Inventor L4 is recorded.**
No new production blocker was found in this gate-only review.

Reviewed topic `00589db`, tooling commit `ec897b6`, trial `655ee26`, and
the README's “Answers to the CI gate review.” The production patch blob
matches `ddce8ad` in both branches.

## Prior findings closed

- **Exact failure locations.** Both sides' known flaky locations are
  removed before moved-line inference, and `--require-complete` bypasses
  that inference entirely. The `:792` to `:900` case and two unrelated
  non-flaky assertions now fail the required gate. The same two IME
  exceptions remain acceptable. [Comparator][compare]
- **Main-process identity.** The launcher creates the Wine test suspended,
  prints its process ID and then resumes it. Required comparison needs a
  summary from that exact process. A child's summary with a matching
  failure count and a missing launcher marker can no longer satisfy it.
  The legacy heuristic is outside the required path. [Launcher][launcher]
  [Summarizer][summary]
- **Numbered popup rounds.** A trace with a duplicate, a mixed numbered
  and unnumbered set, or an out-of-range numbered round fails. With numbered
  input, 12 accepted checks must cover rounds 1 through 12. The parser
  retains compatibility with entirely unnumbered logs. [Round checker][rounds]

## P2 · A timeout or forced exit after the correct summary still passes

The matching-PID branch in `summarize()` sets `main_finished` as soon as
that process printed a summary. It ignores the recorded exit status.
`fin()` then uses only the PID and that flag. Wine emits the summary from
`run_test()` before returning to process teardown (`include/wine/test.h`,
`run_test` and `main`). Thus a candidate that hangs or is killed after
printing the summary can pass the required comparison against a normally
terminated baseline.

I ran the checked-in summarizer and comparator with three synthetic logs
for the same required `win32u` unit. All carried a matching launcher PID
and a clean main summary. The baseline exited normally. The two candidate
logs appended `exit=124` and `exit=137` respectively. Both became
`main_finished: true`, and both strict comparisons returned 0. This is a
confirmed gap in the gate. It was not observed in the cited CI run.
[Summary detection][summary] [Required comparison][compare] [Runner][runner]

Keep the PID check and require positive evidence of normal completion.
For example, the launcher can print a PID and exit-status record only
after a successful wait and exit-code query. The gate can then validate
that record against the matching main summary and the wrapper result.
This preserves ordinary nonzero Wine test exits when they agree with the
summary. It also distinguishes a timeout from a legitimate test failure
count of 124. Add a regression test with a matching main summary followed
by a timeout, alongside a normally completed nonzero test result.
[Launcher][launcher]

## Verification

- All 44 repository self-tests passed locally. Shell syntax and Python
  compilation checks passed. The timeout and forced-exit probes above
  were run independently of the checked-in fixtures.
- [Run 48418695725][run] used trial `655ee26`. I checked the CI logs and
  verified 56 X11 units with zero new failures, two completed native
  `win32u` pairs with equal reported results, and four noncomparable
  advisory `user32` units. The gate required matching-PID summaries for
  the `win32u` pairs. Baseline L3 reproduced `A/A/A` and the parent fault.
  The candidate produced `A/B/B` and 12/12 correct popup orders under
  both KWin and Weston. I did not repeat the runtime tests.
- The recorded v3 KDE L3 and AutoCAD DX12 L4 remain valid for the unchanged
  patch. Inventor 2027 DX11/DX12 L4 remains pending. [Candidate README][readme]

[compare]: https://github.com/Harvi654/winum/blob/00589db/scripts/compare-tests.py#L137-L226
[summary]: https://github.com/Harvi654/winum/blob/00589db/scripts/compare-tests.py#L41-L83
[launcher]: https://github.com/Harvi654/winum/blob/00589db/docs/wine-repro/winewayland-cad/unit-launch.c#L20-L48
[runner]: https://github.com/Harvi654/winum/blob/00589db/scripts/test-wayland-zorder.sh#L156-L184
[rounds]: https://github.com/Harvi654/winum/blob/00589db/docs/wine-repro/winewayland-cad/wl-stack.py#L179-L207
[readme]: https://github.com/Harvi654/winum/blob/00589db/patches/candidates/winewayland-client-subsurface-zorder/README.md#validation
[run]: https://github.com/Harvi654/winum/actions/runs/48418695725
