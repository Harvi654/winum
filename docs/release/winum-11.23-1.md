# winum-11.23-1

Release candidate for Wine 11.23 with 86 winum patches.
See the [signed source verification and upstream audit](wine-11.23-rebase-audit.md).

## New patches

- [RichEdit default tab stop](../patches/riched20-default-tab-stop.md) implements the TOM setter and getter used by Revit.
- [TOM paragraph navigation](../patches/riched20-textrange-expand-paragraph.md) handles six paragraph operations used by Revit's text engine. Revit 2027.4 opened New Project with both changes in the combined 11.22 smoke test.
- [RichEdit target-device scrolling](../patches/riched20-target-device-scroll.md) exposes the full horizontal range of Inventor's text box.
- [OLE RevokeDragDrop](../patches/ole32-revokedragdrop-cross-process.md) follows the Windows behavior when a window belongs to another process, allowing Revit's WebView2 Home page to start.

- [MSXML selection removeAll](../patches/msxml3-selection-removeall.md) fixes the Inventor Content Center crash when changing the standard filter ([Inventor #45](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/45)).

- [Wineserver ancestor visibility](../patches/server-restore-ancestor-visibility.md)
  restores Wine 11.22's ancestor checks for DC clipping, repainting and
  hardware mouse routing. Final Inventor L4 is pending.

## Updated patches

- [XWayland sketch HUD](../patches/winex11-shape-alpha-xwayland.md) v2
  restores a transparent initial background for depth-32 visuals.
  Inventor 2027 L4 on KDE Wayland confirmed the large black areas while
  dragging Line and Rectangle were gone.

## Rebase and validation

All 86 patches apply to the official Wine 11.23 source with `--fuzz=0`.
Five patches needed mechanical updates. The server protocol files were
regenerated with the upstream tool in the complete source tree, taking
protocol 988 to 989. The request trace status-name table is preserved.
`scripts/check-series.sh` requires the Windows run of the strict
`user32:dce` test for the ancestor-visibility patch. Its standalone
Windows measurement confirmed the expected values on both architectures.
Candidate L0 and paired L2 passed with the same patch tree. The PR L0
and the 11.23 maintainer smoke tests are pending.

Wine 11.23 [changes MSI component directory selection during maintenance](https://github.com/wine-mirror/wine/commit/34c80fd64e16d29b8564fed0c1c52168e68c9d7a).
Installed components reuse their registered locations, and target root
resolution no longer uses InstallLocation as TARGETDIR.

Known intermittent L2 results include `ntdll:exception`, `ntdll:time`,
`ntdll:threadpool`, and `urlmon` at `url.c:3535`. In the
[focused XState run](https://github.com/Harvi654/winum/actions/runs/46314125744),
the `test_extended_context` YMM failure occurred in 0/60 runs on vanilla
and 0/60 on the series across i386 and x86_64. Other x86_64
`ntdll:exception` failures occurred in 1/30 vanilla runs and 4/30 series
runs. [CPU and mask details](../patches/ntdll-locate-xstate-feature-enabled.md#winum-1123-1-2026-11-30).

Maintainer L4 on Wine 11.23:

1. In a fresh prefix install Inventor 2027 from the installer image, apply
   Update 2027.2, then install the Nastran 2027 companion. Verify installed
   components remain in place, add-ins load, and Nastran completes mesh,
   solve and results.
2. Exercise Inventor, AutoCAD and Revit on the supported desktop/Wayland
   paths. Include Inventor text editing and the Content Center ISO filter, AutoCAD
   MTEXT and TEXT, and Revit
   Home and New Project in software graphics mode.
3. On KDE Wayland/XWayland, check the Inventor sketch HUD while dragging
   Line and Rectangle, then check for flashing with the ordinary-window
   test application from [Wine MR !12321](https://gitlab.winehq.org/wine/wine/-/merge_requests/12321).
