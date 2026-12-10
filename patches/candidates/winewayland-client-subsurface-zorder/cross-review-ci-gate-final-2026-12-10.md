# Final re-review of the Wayland z-order CI gate

**2026-12-10 · Verdict: ready for the maintainer to add the unchanged v3
patch to `patches/series`.** The final P2 from `1284d81` is closed. The
required KWin gate passed, the `l3-only` decision is recorded, and the
maintainer completed AutoCAD and Inventor L4. No promotion blocker remains
in this review.

Reviewed topic `ff50641`, fix `125bc33`, and trial `b53a2d8`. The production
patch has the same Git blob at `ddce8ad` and both reviewed revisions. This
was a review of the final gate change and validation record.

## Gate finding closed

The launcher names the main process before resuming it and writes its exit
status after waiting for it. The required path demands all three pieces of
evidence: a summary from that PID, the launcher status equal to the capped
failure count in that summary, and the same shell status. A summary printed
before a timeout or kill cannot complete the pair on its own. The earlier
exact-location and numbered-round checks remain in place.
[Launcher][launcher] [Summary check][summary] [Required comparison][compare]

All 47 repository self-tests passed locally. In independent synthetic
probes, an unfinished candidate returned comparison exit 1 against a
completed baseline. The reverse pairing and two unfinished sides returned
2. Both `exit=124` and `exit=137` without a launcher exit record were
rejected. Normal matching results of 4 and 124 passed, as did a failure
count above 255 with a matching capped status. PID, launcher-status and
shell-status mismatches each failed completion. Shell syntax and Python
compilation checks also passed. [Self-tests][selftest]

## Validation and promotion scope

- [Run 48432337991][ci] used trial `b53a2d8`. The compare job reported 56
  X11 units with zero new failures and two completed native KWin `win32u`
  pairs with equal results. Each native `win32u` result had four failures
  and launcher exit 4 on both sides. The four native `user32:win` and
  `user32:msg` results remained advisory, with main-process exit 1 before
  a matching summary. The X11 comparison covers those suites separately.
- KWin L3 passed. The baseline was `A/A/A` and reproduced `no parent`.
  The candidate was `A/B/B` and completed all 12 numbered popup checks.
  Weston reproduced the baseline parent assertion and observed `A/B/B`
  and 12/12 correct candidate rounds before its own abort. The advisory
  Weston candidate step was **incomplete**. The required result comes
  from KWin. I reviewed the CI results without rerunning Wine or CAD.
- The maintainer recorded v3 KDE L3 and AutoCAD 2027.1.1 DX12 and
  Inventor 2027 DX11/DX12 L4. Inventor's same-prefix baseline comparison
  was on DX12. The DX11 maximize issue has no paired DX11 baseline in
  the record. Keep that attribution open. It does not change the recorded
  orbit result or the promotion verdict. The patch page records the
  maintainer's `l3-only` decision dated 2026-12-10.
  [Patch validation][page]

[launcher]: https://github.com/Harvi654/winum/blob/ff50641/docs/wine-repro/winewayland-cad/unit-launch.c#L39-L50
[summary]: https://github.com/Harvi654/winum/blob/ff50641/scripts/compare-tests.py#L57-L88
[compare]: https://github.com/Harvi654/winum/blob/ff50641/scripts/compare-tests.py#L144-L209
[selftest]: https://github.com/Harvi654/winum/blob/ff50641/scripts/selftest-zorder-gate.sh
[ci]: https://github.com/Harvi654/winum/actions/runs/48432337991
[page]: https://github.com/Harvi654/winum/blob/ff50641/docs/patches/winewayland-client-subsurface-zorder.md#validation
