# Restore ancestor visibility in wineserver

<!-- winum-test: l1 -->

Wine commit [8bc4cedf](https://github.com/wine-mirror/wine/commit/8bc4cedf9d75c81e51df021ce466a21d6ab46df5)
refactored window-style checks. Its new `is_visible()` tests the local
WS_VISIBLE bit. The previous helper also walked the parent chain and
rejected children of minimized parents. Some callers kept the same
source expression and acquired the local meaning. The handle wrapper
also lost its successful termination at the root.

The maintainer observed paint-through from the hidden Table View into
Select after changing size in Inventor 2027 Content Center ISO 4162.
The direct parent [7c722302](https://github.com/Harvi654/winum/actions/runs/46704633499)
drew correctly. [8bc4cedf](https://github.com/Harvi654/winum/actions/runs/46554885468)
reproduced the issue. Release 11.23 also reproduced it with the original
80-patch series on the same prefix that worked with winum-11.22-3.

## Source mapping

The lines below are from the upstream tags, before applying winum.

| Wine 11.22 | Wine 11.23 | Original recursive check restored |
| ---: | ---: | --- |
| 897 | 945–956 | `is_window_visible()`: handle wrapper |
| 1270 | 1325 | `get_visible_region()`: DC visible region |
| 1812 | 1865 | `get_window_update_flags()`: root of the repaint query |
| 1946 | 1998 | `set_window_pos()`: parent visibility before computing the old region |
| 2111 | 2169 | `set_window_region()`: redraw after changing a region |
| 2145 | 2203 | `free_window_handle()`: hide before destruction |
| 2780 | 2883 | `set_window_pos` request handler: return the surface window |
| 2950 | 3053 | `get_window_region` request handler: surface region |
| 3081 | 3184 | `set_window_rect_visible()`: exposing a window |
| 3135 | 3237 | `redraw_window` request handler: skip invisible roots |

The root check at line 1812 belongs to `get_window_update_flags()`.
Point lookup, sibling clipping, the per-child repaint scans, and the set_window_pos cursor
updates used local style checks before the refactor and keep them here.
The tree walk returns true after a valid all-visible chain ends. The handle
wrapper rejects an invalid handle before calling it.

## Measurement and validation

The offline Windows 10 measurements on 2026-12-01 agreed on x86_64 and
i686. In all four cases (ordinary and parent DC with one or two parent
levels), a visible-style child below a hidden parent had NULLREGION and
an empty clip rectangle. Wine 7c722302 agreed. Wine 8bc4cedf instead
returned SIMPLEREGION and a 242 × 156 clip. The sample screen pixel
remained green in the standalone Wine test. [Wine measurements](https://github.com/Harvi654/winum/actions/runs/46717126355)

| Check | Status |
| --- | --- |
| v1 runtime | [46724468050](https://github.com/Harvi654/winum/actions/runs/46724468050), isolated DC check for Inventor L4 |
| v2 strict test | The same `user32:dce` test as v1 in `patches/tests-first` |
| Windows L1 | Offline Windows 10, 2026-12-01, strict `user32:dce` from [run 46727837294](https://github.com/Harvi654/winum/actions/runs/46727837294): 231 checks per architecture, zero failures, skips, or todo checks, exit 0 on x86_64 and i386. |
| L0 | [46727837886](https://github.com/Harvi654/winum/actions/runs/46727837886) passed on x86_64 and i386. [PR #5 L0](https://github.com/Harvi654/winum/actions/runs/46742837391) also passed. |
| Paired L2 | [46727837294](https://github.com/Harvi654/winum/actions/runs/46727837294) passed with zero new regressions across 146 test units. Both hidden-ancestor assertions failed on vanilla and passed with the candidate on each architecture. |
| Final Inventor L4 | 2026-12-01: ISO 4162 Select and Table View worked on the [v2 runtime](https://github.com/Harvi654/winum/actions/runs/46727837886). Start took 21 seconds on a fresh prefix copy, matching 11.22-3. |
| Cross review | Approved, 2026-12-01. See the review below. |

A separate RedrawWindow/UpdateWindow test is open. Those calls delivered
zero WM_PAINT messages in the offline Windows probe and on both bisect
runtimes. Additional coverage would need a case that exercises the
restored update and redraw entry points directly.

A cross-window hardware mouse routing test is open. It needs a visible
target window and coordinates over a different window, with mouse
capture cleared. The test should exercise the server's hardware input
path and compare the selected target with Windows. Posting or sending
WM_MOUSEMOVE directly to the target would bypass this path.

## Draft Wine bug report

**A visible-style child under a hidden parent receives a nonempty DC clip**

Create a visible top-level window and a visible child container. Create
a control with WS_CHILD | WS_VISIBLE inside that container. Hide the
container, then get the control's DC with GetDC and query GetClipBox.
The control still has WS_VISIBLE in its own style and IsWindowVisible
returns false.

Windows 10 and Wine before 8bc4cedf return NULLREGION with an empty
rectangle. Wine 11.23 returns SIMPLEREGION and a nonempty box. In
Inventor 2027, rows of a hidden table can draw over a different tab.
The first bad commit in the Inventor bisect is 8bc4cedf. The synthetic
program reproduces the DC clipping difference, while its sample pixel
stays unchanged.

There is also a mouse routing regression. In Wine 11.23,
`is_window_visible()` uses an unconditional loop and reaches
`is_visible(NULL)` on an otherwise visible chain. It returns 0 for
every handle. In `server/queue.c`, the desktop cursor window check
(line 545) and hardware mouse targeting without capture (line 1789)
therefore always use `shallow_window_from_point()`. A supplied visible,
nontransparent target can be replaced by the window at the input
coordinates. The DC probe covers only the clipping symptom.

Attach the [standalone C reproducer](https://github.com/Harvi654/winum/blob/f71a91a920c4ec3f1c60332bb47d5492c7903a76/docs/wine-repro/server-hidden-ancestor-paint/measure.c).

## Cross review (Claude Opus 5.5, 2026-12-01)

Read in full: the v2 patch, this page, `server/window.c` of wine-11.22 and
wine-11.23 and the diff of `8bc4cedf`. Approved for the series.

- The ten places match: every caller that used the recursive
  `is_visible()` in 11.22 (lines 897 wrapper, 1270, 1812, 1946, 2111,
  2145, 2780, 2950, 3081, 3135) now calls `is_visible_tree()`, and no
  other caller changes. Checks that were already local in 11.22 (the
  `from_child` loop in `get_window_update_flags`, sibling walks) stay on
  `is_visible()`.
- `is_visible_tree()` is the 11.22 walk written with the new helpers;
  `is_minimized( NULL )` is false, so the walk ends cleanly at the top.
- Additional upstream finding for the bug report: in wine-11.23
  `is_window_visible()` loops with `for (;;)` until `is_visible( NULL )`
  fails, so it **always returns 0**. Its two callers are in
  `server/queue.c`: the desktop cursor window (line 545) and the target of
  mouse messages without capture (line 1789), which therefore always fall
  back to `shallow_window_from_point()` instead of the message's own
  window. v2 restores the 11.22 result there too. Worth stating in the
  Wine bug report, since it changes mouse message routing, not only
  painting.
- Open (not blocking): a test for the queue.c path (mouse message to a
  visible window whose point lies over another window) would document the
  routing part; the RedrawWindow/UpdateWindow case stays open as written
  above.
