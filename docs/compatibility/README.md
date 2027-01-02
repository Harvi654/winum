# Compatibility guide

Start with a visible failure. Find the smallest Windows operation that
explains it, then check where Wine first diverges. A successful CAD session
can still hide a regression in another renderer or window arrangement.

| Question | Read first |
| --- | --- |
| Who owns this window, where can it draw, and who gets the click? | [Windows and coordinates](windows.md) |
| The app presents frames. Why is the wrong one visible? | [Rendering and composition](rendering.md) |
| Who owns a picture, which one is shown, and when may it go? | [Who owns which picture](surface-ownership.md) |
| Which Wine function places the window or presents a frame? | [Wine 11.23 source map](wine-11.23.md) |
| Which overlaps need live experiments before integration? | [Integration risks](integration-risks.md) |
| What becomes of each AutoCAD and pull request 14 patch, and in which order? | [One build from both sides](consolidation.md) |
| What was found reading the AutoCAD patches of the first step? | [Second reading](review-autocad-step1.md) |
| How are both programs compared on both references? | [Baseline](baseline.md) |
| What did the review of step5 find, and what comes next? | [Review of step5 and roadmap](review-step5.md) |
| What has to be reviewed in step6 to step10? | [Review request](review-request-step10.md) |
| What did that review find, and what was done? | [Review of step10](review-step10.md) |
| What has to be reviewed in step11 to step15? | [Review request](review-request-step15.md) |
| What did that review find, and what is step16? | [Review of step15](review-step15.md) |
| What has to be reviewed in step16? | [Review request](review-request-step16.md) |
| What did that review find, and what is step17? | [Review of step16](review-step16.md) |
| What has to be reviewed in step17 to step21? | [Review request](review-request-step21.md) |
| What did that review find, and what is step24? | [Review of step21](review-step21.md) |
| What has to be reviewed in step24? | [Review request](review-request-step24.md) |
| What did that review find, and what is step25? | [Review of step24](review-step24.md) |
| What did the review of step26 find, and what is step27? | [Review of step26](review-step26.md) |
| What did the review of step30 find, and what is step31? | [Review of step30](review-step30.md) |
| What is asked about step31? | [Review request](review-request-step31.md) |
| What did that review find, and what are step32 to step34? | [Review of step31](review-step31.md) |
| What is asked about step34? | [Review request](review-request-step34.md) |
| What did that review find, and what is step35? | [Review of step34](review-step34.md) |
| What is asked about step35? | [Review request](review-request-step35.md) |
| What did that review find, and what are step36 and step37? | [Review of step35](review-step35.md) |
| What is asked about step37? | [Review request](review-request-step37.md) |
| What did that review find, and what is step38? | [Review of step37](review-step37.md) |
| What did the review of step38 find, and what is step39? | [Review of step38](review-step38.md) |
| What did the review of step39 find, and what is step40? | [Review of step39](review-step39.md) |
| Why is there black behind a menu in GNOME? | [A transparent window over the whole screen](../wine-repro/winewayland-clear-fullscreen/README.md) |
| Maximized, minimized, fullscreen: who decides, and what isn't right? | [The states of a window](window-state-machine.md) |
| How much of pull request 14 is in the combined build? | [What is used](pr14-used.md) |
| How is step24 tested on NVIDIA and Hyprland? | [Guide for testers](testing-nvidia-hyprland.md) |
| Which candidates were selected, duplicated or blocked? | [Patch inventory](inventory.md) |
| What changes on Wine 12 and what should we retest? | [External comparison](external-comparison.md) |
| Is the UI waiting, losing input or doing expensive work? | [Input, text and waits](input.md) |
| How can another person reproduce or disprove the explanation? | [Evidence and experiment template](evidence.md) |
| Which combinations matter for the upcoming integration? | [Wayland coverage](wayland.md) |
| Can the PR 14 harness establish a pass? | [Harness findings and controls](harness.md) |
| Starting a new Claude or Codex review? | [Independent review brief](review.md) |

## Where to write a finding

1. Keep reusable questions, API references and a short worked example here.
   Add a new topic to this index when a mechanism spans multiple fixes.
2. Keep the actual probe, commands and sanitized results in
   [wine-repro](../wine-repro/). Link the exact revision when the probe
   lives on a separate branch.
3. Put implementation history, validation levels and remaining risks on
   the [patch page](../patches/README.md). Keep rebuild steps in the
   candidate directory. Only [series](../../patches/series) selects normal patches.
4. When a result changes, add the new build and conditions to the evidence
   record. Link the superseding result and retain the earlier counterexample.

[Repository rules](../../AGENTS.md) govern clean-room work, validation and
review. This guide adds working examples. Its proposed tests carry no
validation credit until someone runs them. The initial scope is windowing
and text on Wine 11.23. Recheck source paths and assumptions on each rebase.
