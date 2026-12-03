# winum-11.23-1

Release candidate for Wine 11.23 with 86 winum patches.
See the [signed source verification and upstream audit](wine-11.23-rebase-audit.md).

## New patches

- [RichEdit default tab stop](../patches/riched20-default-tab-stop.md) implements the TOM setter and getter used by Revit.
- [TOM paragraph navigation](../patches/riched20-textrange-expand-paragraph.md) handles six paragraph operations used by Revit's text engine. Revit 2027.4 opened New Project with both changes in the combined 11.22 smoke test.
- [RichEdit target-device scrolling](../patches/riched20-target-device-scroll.md) exposes the full horizontal range of Inventor's text box.
- [OLE RevokeDragDrop](../patches/ole32-revokedragdrop-cross-process.md) follows the Windows behavior when a window belongs to another process, allowing Revit's WebView2 Home page to start.

- [MSXML selection removeAll](../patches/msxml3-selection-removeall.md) fixes the Inventor Content Center crash when changing the standard filter ([Inventor #45](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/issues/45)).

## Fixed Wine 11.23 regressions

- [XWayland sketch HUD](../patches/winex11-shape-alpha-xwayland.md) v2
  restores a transparent initial background for depth-32 visuals after
  upstream commit `73f7ca40`. Inventor's sketch HUD draws correctly while
  dragging Line and Rectangle.
- [Wineserver ancestor visibility](../patches/server-restore-ancestor-visibility.md) v2
  restores the ancestor checks lost in `8bc4cedf`. Inventor ISO 4162
  Select stays clear of rows from the hidden Table View. The change
  also restores ancestor visibility checks used by hardware mouse routing.

## Rebase and validation

All 86 patches apply to the official Wine 11.23 source with `--fuzz=0`.
Five patches needed mechanical updates. The server protocol files were
regenerated with the upstream tool in the complete source tree, taking
protocol 988 to 989. The request trace status-name table is preserved.
`scripts/check-series.sh` passes for all 86 patches. The strict
`user32:dce` test passed on offline Windows 10 with 231 checks and zero
failures on each architecture. Candidate L0 and paired L2 passed with
the same patch tree. The [PR L0 build](https://github.com/Harvi654/winum/actions/runs/46742837391)
passed on x86_64 and i386.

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

## Maintainer L4

- **Inventor 2027, 2026-12-01:** start took 21 seconds on a fresh prefix
  copy, matching 11.22-3. The sketch HUD and ISO 4162 Table View worked
  on the [validated runtime](https://github.com/Harvi654/winum/actions/runs/46727837886).
- **Inventor 2027, 2026-12-03** (runtime of
  [run 46742837391](https://github.com/Harvi654/winum/actions/runs/46742837391),
  copy of the maintainer's prefix): the Content Center filter changed
  several times without a crash (the msxml3 `removeAll` fix), parts,
  assemblies and drawings saved and reopened, ISO 4162 Table View and the
  sketch HUD, restart without a new sign-in, GPU ray tracing on DirectX
  12. Seen, not caused by this release: on DirectX 11 GPU ray tracing
  draws nothing (it needs DirectX 12, as before); several identical parts
  drawn as one on DirectX 12 (Inventor issue #59, the same on 11.22-3); in
  the ISO 4018 size dialog, jumping from small to large sizes refreshes
  the length list slowly (to compare with Windows).
- **AutoCAD 2027, 2026-12-03** (same runtime, copy of the prefix with
  Wine's own Direct3D, as AutoCAD uses it): start, drawing, 3D orbit,
  MTEXT created and edited, saved, closed and reopened.
- **Revit 2027, 2026-12-03** (same runtime, copy of the prefix): start,
  New Project with the Czech template and software rendering, saved and
  reopened. Unchanged from 11.22-3: a project opens only with hardware
  rendering off, and newly drawn elements are not shown (known).

The Wine 11.23 MSI maintenance change can be checked separately with
a fresh Inventor 2027 install, Update 2027.2, and the Nastran companion.
