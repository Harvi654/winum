# Native Wayland integration after winum-11.23-2

Decision from [PR 14](https://github.com/Harvi654/winum/pull/14).
Focus development and per-change desktop testing on native Wayland.
Keep X11 buildable and selectable. Preserve explicit driver choices.
The installer default is a separate rollout after validation on both
desktops. The existing Wine DLL CI running under Xvfb does not cover
native Wayland behavior.

## Parallel release

Release candidate 6a17f03 has the same series and build inputs as 144ea4e.
Review the [paired suite](https://github.com/Harvi654/winum/actions/runs/51100586984)
for missing units and regressions before merging the release branch.
The maintainer signs the release tag. Keep the 11.23-2 series separate
from the following integration work and retain the prior package for rollback.

## Separate EDIT integration candidates

Keep the v6 [forced line break](patches/comctl32-edit-forced-wrap.md)
and [format width](patches/comctl32-edit-rect.md) patches together for
integration testing after the GDI fallback improvement. Keep their tests
and commits separate. Neither patch is in winum-11.23-2.
The [boundary results](wine-repro/user32-edit-wrap/README.md#first-linux-retest)
support the layout fixes. Preserve the intermittent DIM hang as an open
issue and verify the embedded tests and paired controls before promotion.

## Comparison and order

Keep PR head eac7111 as the Inventor reference and 9b6b87c as the
AutoCAD reference. Preserve krokosik's authorship on imported commits.
The following is an application check and a plan, not a full PR review.

1. Review the harness eac7111 separately, including process cleanup and
   prefix isolation. Run it on both references. Record floating and tiled
   dimensions, black frames, border pixels and remote presentation latency.
2. Keep the release z-order v3 and foreign cursor fixes. Omit the duplicate
   scale-event-deadlock and foreign-cursor patches. The GL other-process
   and remote-swapchain-finish directories match PR 14 exactly. Test the
   existing adaptation of a999394 in win32u-presenter with frame handoff.
   Never apply a second presenter on top.
3. Trial initial-toplevel-scale (4cbf9c2), layered surface retention
   (9988ae5), compositor fullscreen (9457c49), then captioned window
   detection (f607491). Each applied with zero fuzz in that sequence
   on the affected Wine 11.23 files after replaying the presenter stack.
   The fallback patch touches a separate GDI file. Compile and test each
   increment before promotion. Check mixed-DPI monitor changes, WPF
   shadows, pointer confinement and fullscreen toggles.
4. Reconcile hide-obscured-client and current-client-surface together,
   then unmanaged-owned-popup-v2, then maximized-work-area. Each had
   rejected hunks when tried individually against the AutoCAD stack.
   Compare behavior before porting individual changes. Avoid duplicate
   ownership, clipping or geometry policies. Remove dependence on trial
   work rectangles and temporary BorderWidth overrides before rollout.
5. Keep shared GDI text performance and wrapping in separate reviews.
   Run the same control workload against Windows before changing layout.

## Acceptance

Check AutoCAD and Inventor on KDE/AMD at 100% and Hyprland/NVIDIA at
125%, including mixed scales where available. Record graphics backend,
driver, compositor, work area and build. Check AutoCAD Start, Open/Cancel,
drawing switches, Delete, DIM, resize, snap, maximize and repeated exits.
Check Inventor GPU Home, project to part transitions, sketch selection,
Extrude, popups and cursor. Treat freezes, missing panels or blank Home
as blockers. Keep the two reference packages until the combined build
passes both applications. Review shared changes independently before
promotion. Switch new installations to Wayland on supported sessions
and retain an explicit X11 option.
