# PR 14 harness assessment

[Guide](README.md) · [Integration matrix](wayland.md) · [Pinned source](https://github.com/Harvi654/winum/tree/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/tools/wayland-harness)

**Decision for eac7111.** Keep exploratory observations. Withhold automated
pass credit. Defer the Inventor end-to-end run until isolation, cleanup and
verdict checks are verified. This assessment concerns the harness only.
Paths below are relative to tools/wayland-harness.

## Before running a real application

| ID | Evidence and risk | Required check for this harness |
| --- | --- | --- |
| H7 | stop.sh:7–11 trusts a cached group ID, vptr.sh:29 reads a saved PID, scenario.sh:12,36 uses name-wide pkill | Use private per-run runtime state and scoped supervision. Refuse unverifiable ownership. A stale PID and a parallel run must leave unrelated processes alive. |
| H8 | inventor/run.sh:6–8 redirects data, state and cache. The launcher can register host URL handlers. Actual host changes remain unverified. | Disable host registration, isolate HOME and XDG config, scope runtime sockets to the nested session and verify host associations are unchanged after interruption. |
| H1 | scenario.sh:20–23 can analyze a previous PNG after capture failure | Require a successful capture into a unique path for the intended window and step. Preload an old valid image and force a failed capture. Expect INCOMPLETE. |
| H2 | inventor/e2e.sh:26–41 continues after a Home timeout, accepts empty hover output and exits zero | Verify startup, target, transitions and exit. Fail a confirmed timeout. Report failed observers as INCOMPLETE. Require successful hover measurement and parsed numeric on/off times. |

The independent review reported simulated failures with substituted tools.
The source checks above support those paths. No live Inventor or nested
Hyprland run was used for this assessment.

## Before trusting a frame result

- **H6** — [Synthetic replay](../wine-repro/wayland-harness-review/README.md)
  reproduced ten false accepts in sixteen images. Compare the full expected
  child, client and remaining bottom margin with explicit pixel tolerances.
  Include both a valid control and deliberately damaged images.
- **H3** — frametest.c:39–48 repeats solid blue. Encode frame identity and
  match it to the producer log. Pause only the controlled remote child
  during a required redraw. The previous frame must fail the freshness
  check. An idle lazy child need not advance until invalidated.
- **H4** — frametest.c:109–112,162,176 permits local periodic repaint in lazy
  mode and forwards dpi only in first position. Reject unknown options,
  report effective modes in both processes and count paints while idle.
- **H5** — scenario.sh:28–34 requests toggles. A single tiled window may
  already fill the output. Verify the targeted window, state and measured
  size delta with a companion window. A state-only change cannot establish
  a resize. Repeat with no size change as a control.

Use [three verdicts](evidence.md) per step and aggregate them explicitly.
A successful shell exit by itself cannot certify a scenario.

## Review scope and follow-up

The first supplied report details H1–H8. Its additional M1–M11 and
N1–N2 findings referenced in the second review remain deferred pending
their original text. Do not infer their contents from the second review's
separate numbering. The expanded [replay](../wine-repro/wayland-harness-review/README.md)
checks displaced windows and shifted or undersized children as well.
