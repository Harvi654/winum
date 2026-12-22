# Cross review of the tightened Wayland z-order CI gate

**2026-12-09 · Verdict: hold outside `patches/series`.** The production
patch is unchanged and the v3 production verdict stands. The revised CI
handles the original incomplete-pair and Weston failure cases, but I
verified two further false passes in the required comparison. Fix those
before promotion. Inventor L4 is the remaining maintainer validation.

Reviewed topic `31d96cb`, trial `024126e`, gate changes `4bd2da9`,
`e6ea7a9`, `0bb1bc4`, `18ad11b` and `daf5e40`, the candidate README and
the v3 review. The Wine patch blob is identical at `ddce8ad`, `31d96cb`
and `024126e`.

## P1 · No new production findings

The scope of this review is the gate and the recorded v3 validation.
The two earlier production blockers remain closed. The gate now returns
2 for an incomplete required pair. A candidate-only compositor exit,
a missing required unit, a baseline-only timeout and two timeouts all
keep the required comparison from passing in the checked cases. The
separate Weston verdict preserves parsed wrong order, `FAIL` and protocol
errors even if the compositor exits later. Orphan positioning is now
recognized. These cases are covered by the 36 checked-in self-tests.
[Self-tests][selftest] [Weston verdict][verdict]

## P2 · Required comparisons can still pass false negatives

### The moved-line heuristic can consume an unlisted failure

`compare-tests.py` runs `split_moved()` before excluding known-flaky
locations. That heuristic accepts any equal-count pair of disappearing
and appearing failure lines in the same file. It does not check whether
the test source changed or whether the failures came from the same
assertion. The paired branches here use identical test sources.

I ran the required comparison with one failure at agreed flaky line
`win32u.c:792` on the baseline and one failure at unlisted line
`win32u.c:900` on the candidate. It returned 0 and reported the assertion
as moved by 108 lines. Two unrelated non-flaky assertions can be paired
away in the same manner. The test titled “a known flaky location does not
hide another” does not present a disappearing baseline failure, so it
misses this interaction. Compare exact locations on this gate, where the
tests are identical, and keep known flakes out of any moved-line inference.
[Moved-line heuristic][moved] [Filter order][filter] [Gate options][gate]

### The summary heuristic can accept a child as the main process

The last summary having the highest assertion count and matching the
process exit code does not establish process identity. I passed a log
containing only a child summary with one failure and the parent's `exit=1`
to the summarizer. It set `main_finished` to `true`. If the required
baseline contains the same assertion, a candidate whose parent died
before its summary can therefore pass the comparison. The analogous
collision is possible with a timeout exit value if a child's failure
count happens to equal it. Wine 11.23 already puts the producing process
ID on each summary (`include/wine/test.h:791`). Identify the main process
in the runner, or have the harness emit an explicit main-completion
marker that can be matched to the summary. Add the matching-exit child
case to the self-test. The current heuristic correctly classifies the
observed `user32` failures and is still useful as a diagnostic.
[Summary detection][summary] [Current fixture][selftest]

## P3 · Round identity and test scope

- `--rounds 12` validates the number of parsed checks. The round numbers
  are only used to explain shortages. A synthetic trace with 12 copies of
  round 1 returned 0. Require round IDs 1 through 12 exactly once in the
  gate. The one-call `WriteFile` avoids the observed split-line failure.
  This is a test-strengthening finding. I saw no evidence of duplicate
  rounds in the recorded run. [Round checker][parser]
- The two IME assertions at `win32u.c:792` and `:848` are a reasonable
  targeted exception for the native `win32u` pair on the reviewed Wine
  base. The README documents flips across builds and architectures,
  preceding this exception, and the patch leaves the IME implementation
  alone. The comparison still reports their changes. Keep the exception
  specific to these checks, and revalidate it on a source rebase. My
  objection is the interaction with the comparator above, not the two
  documented entries. [Evidence and scope][readme]
- The four native `user32:win` and `user32:msg` results are advisory, as
  neither side completed the main unit in the recorded run. The two
  `win32u` architecture pairs hold the native L2 gate and the X11 suite
  supplies the full paired `user32` comparison in this run. That is a
  reasonable scope for this candidate while the baseline failures remain
  documented. It provides no completed native L2 coverage for those four
  units. [Gate options][gate] [CI comparison][run]

## Verified results

I ran all 36 checked-in gate self-tests locally. They passed. The
additional synthetic cases documented above produced the false passes
independently. In [run 48402233981][run] I verified zero reported
regressions across 56 X11 units, two completed native `win32u` pairs and
four advisory native `user32` pairs. Both exempt lines appeared on the
candidate side of the x86-64 native pair and were listed in the summary.
KWin and Weston reproduced the baseline parent fault, and the candidate
reported `A/B/B` and 12/12 correct popup orders under both. The CI gaps
limit what future green runs guarantee. They do not overturn the positive
L3 evidence in this run. I did not repeat the Wine or KDE runtime tests.

The README records the maintainer's v3 KDE L3 and AutoCAD 2027.1.1 DX12
L4. Inventor 2027 DX11/DX12 L4 is pending. After the required CI false
passes are addressed, Inventor is the remaining recorded promotion gate.
[Maintainer validation][readme]

[selftest]: https://github.com/Harvi654/winum/blob/31d96cb/scripts/selftest-zorder-gate.sh
[verdict]: https://github.com/Harvi654/winum/blob/31d96cb/scripts/lib/zorder-verdict.sh#L34-L53
[moved]: https://github.com/Harvi654/winum/blob/31d96cb/scripts/compare-tests.py#L93-L123
[filter]: https://github.com/Harvi654/winum/blob/31d96cb/scripts/compare-tests.py#L190-L204
[summary]: https://github.com/Harvi654/winum/blob/31d96cb/scripts/compare-tests.py#L38-L75
[parser]: https://github.com/Harvi654/winum/blob/31d96cb/docs/wine-repro/winewayland-cad/wl-stack.py#L179-L197
[gate]: https://github.com/Harvi654/winum/blob/31d96cb/.github/workflows/test-winewayland-client-subsurface-zorder.yml#L110-L137
[readme]: https://github.com/Harvi654/winum/blob/31d96cb/patches/candidates/winewayland-client-subsurface-zorder/README.md#validation
[run]: https://github.com/Harvi654/winum/actions/runs/48402233981
