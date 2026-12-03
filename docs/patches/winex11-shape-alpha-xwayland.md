# winex11-shape-alpha-xwayland.patch

<!-- winum-test: l3-only: Xwayland compositor alpha and X11 shapes have no Windows counterpart; reproducer in docs/wine-repro/winex11-shape-alpha-xwayland -->

*Status page. Levels as in winum's AGENTS.md. "Not recorded" means no result was written down, not that the check failed.*

- **DLL:** `winex11.drv`
- **Origin:** Autodesk-Inventor-for-Linux, commit `6697e7a`, first shipped in `wine-11.19-1`
- **In winum:** `patches/series` from winum-11.20-1

## Problem as the user saw it

Sketch input boxes had black rectangles around them under Xwayland.

## Cause and fix

Under Xwayland a window clipped with `SetWindowRgn` gets an ARGB visual and the pixels outside the region are transparent (compositors ignore the X shape).

## Wine test

No Windows test for Xwayland visual/compositor behavior. The own-dialog
fixture with region reset and excluded-window controls is in
[`winex11-shape-alpha-xwayland`](../wine-repro/winex11-shape-alpha-xwayland/README.md).

## Validation

| Level | Result |
| --- | --- |
| L0 | Inventor Wine release `wine-11.19-1` (2026-10-19, CI) and later; winum CI, full build of the 27-patch series, both architectures, no fuzz (2026-11-06) |
| L1 | L3 only: the changed X11/compositor path is absent on Windows |
| L2 | not recorded per patch |
| L3 | reproducer added 2026-11-09; 2026-11-11, [run 42999903587](../wine-repro/l3-ci-2026-11-11/README.md), KDE Wayland: ARGB visual chosen only for the eligible targets; all five cases transparent with the patch; the opaque rectangle did not appear without it (unreproduced on this compositor) |
| L4 | No black rectangles. (Inventor, maintainer) |
| L5 | in Inventor's runtime since `wine-11.19-1` (2026-10-19); a week of use not formally recorded - maintainer to confirm |
| Cross review | not recorded (written before the cross-review rule) |

### winum-11.22-1 (Wine 11.22)

| Level | Result | Date |
| --- | --- | --- |
| L0 | the whole series on the official Wine 11.22 archive, both architectures, `--fuzz=0` ([run 43703211594](https://github.com/Harvi654/winum/actions/runs/43703211594)) | 2026-11-15 |
| L1 | no Windows L1 (`l3-only`, reason above); the patch is the same as in winum-11.20-2 | - |
| L2 | [run 43703213332](https://github.com/Harvi654/winum/actions/runs/43703213332), group g3 re-run [43739605851](https://github.com/Harvi654/winum/actions/runs/43739605851), paired against vanilla Wine 11.22: only the known flaky failures (ntdll threadpool, ntdll time, urlmon `url.c:3535` not repeated in the re-run); the workflow shows "failure" because of these | 2026-11-15 |
| L4 | Inventor 2027 on a copy of the maintainer's prefix: import, parts, assemblies (maintainer) - a smoke test of the build, not a retest of this patch's own feature. SOLIDWORKS and AutoCAD: deferred (not being worked on since 2026-11-09, AGENTS.md) | 2026-11-15 |

## Open points

No Wine test (Xwayland compositor behaviour).

## Evidence

Autodesk-Inventor-for-Linux [`docs/arch-hyprland.md`](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/blob/main/docs/arch-hyprland.md) (search for the patch name).


## v2 (2026-11-29)

On KDE Wayland with Inventor running through XWayland, winum 11.23-1 shows
black areas around the sketch HUD while dragging. They disappear after the
redraw on confirmation. The maintainer reports that winum 11.22-3 behaved
correctly. Wine commit `73f7ca40` removed the X window background pixel to
avoid flashing in ordinary windows. The HUD may map before the first surface
flush has made the pixels outside its region transparent.

Build A restored `9339e6cc` for all visuals to test the cause. Build B
sets a transparent background only for depth-32 visuals, preserving Wine
11.23 defaults for other visuals.

| Check | Date | Result |
| --- | --- | --- |
| L4, Inventor 2027 | 2026-11-29 | On KDE Wayland/XWayland in a prefix copy, both [A](https://github.com/Harvi654/winum/actions/runs/46316197025) and [B](https://github.com/Harvi654/winum/actions/runs/46316143875) removed the large black areas while dragging Line and Rectangle. B is the candidate. |
| Final L4, Inventor 2027 | 2026-12-01 | Maintainer confirmed correct sketch HUD behavior on the [winum-11.23-1 test runtime](https://github.com/Harvi654/winum/actions/runs/46727837886). |
| Cross review | 2026-11-30 | The maintainer read the entire B patch and approved the depth-32 guard in `get_window_attributes()`, the upstream reference, and the dated patch header. |
| L3 | 2026-11-30 | API-level, visual check not possible in CI (nested KWin). The final [run 46322880231](https://github.com/Harvi654/winum/actions/runs/46322880231) recorded `complete=1 api_failed=0` for the shaped-popup sequence. The screenshots were black even at the green control point, so the CI series was stopped after four attempts. |

### Remaining observations

- L4 open: check for flashing with the [test application from Wine MR !12321](https://gitlab.winehq.org/wine/wine/-/merge_requests/12321).
  B sets the background only on depth-32 visuals, leaving other windows
  on the upstream path. Nested CI did not provide a visual result.

- Small black marks next to the HUD text cursor can appear during fast
  drags in A and B. On 2026-11-30 the maintainer confirmed they also
  occur on winum-11.22-3. Low priority, outside the release regression.
- The black strip above the Nastran results legend persists with
  `WINE_X11_SHAPE_ALPHA=0`, and the `+x11drv` trace showed no ARGB window.
  Tracked separately in the [Inventor project notes](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/blob/main/docs/arch-hyprland.md)
  (2026-11-24).
