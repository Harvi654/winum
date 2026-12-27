# One Wayland build from both sides

[Guide](README.md) · [Inventory with links to every patch](inventory.md) · [Neutron, Proton, Staging, Wine 12](external-comparison.md)

State on 2026-12-26. A = our AutoCAD work (Codex, up to 8190ece), B = krokosik's
[pull request 14](https://github.com/Harvi654/winum/pull/14) at eac7111, C = the remote GL core and later candidates.
This is the list that nothing may drop out of. "Proposed" is a proposal until measured. Nothing here is approved for
patches/series.

Codex agreed with this plan on 2026-12-26 ([sixth review](../wine-repro/win32u-keyed-mutex-owner-exit/review-v7.md)), with remarks that are
worked in below, also those of the [seventh](../wine-repro/win32u-keyed-mutex-owner-exit/review-v8.md). The
[eighth](../wine-repro/win32u-keyed-mutex-owner-exit/review-v9.md) approved this plan for experiments. It approved the direction for
experiments on 11.23, not all patches in full. That is still needed before any approval.

## What the test builds are

| Build | A | B | C | Meant for |
| --- | --- | --- | --- | --- |
| 9b6b87c (fallback) | A01–A20 | only as A17, A18, A19 | none | reference for AutoCAD |
| pr14 | A17, A18 (the same files) | B01–B04, B06–B13 | RGB10 | reference for Inventor |
| core (k1-host-exit-v8) | A01, A09, A17, A19 | B01 (is A17) | core | tests of the core only |
| pr14-core, -2 to -7 | A17, A18, and A19 inside of the core | B01–B04, B06–B11, B13 | core, RGB10; -2: four fixes; -3: two of them newer; -4: resize v2 and rare failures; -5: windows of another process, own images; -6: leaks and a hang after failures; -7: the mouse goes through invisible parts of a window | which presenter is better, in Inventor. **pr14-core-7 is the reference for Inventor** (2026-12-27: the rectangle and Finish Sketch are right; with -6 already: the Home page is right, DirectX 11 and 12) |

**None of them is the combined build.** pr14-core-7 has 3 of the 22 AutoCAD patches, and the released
winewayland-client-subsurface-zorder v3 is taken out of it, because B02 and B03 change the same functions. AutoCAD is expected
to be worse with it than with 9b6b87c. Don't use it to judge AutoCAD.

9b6b87c does not have A21 and A22 either. They need a reference of their own: 9b6b87c with and without the two.

## Every patch and what happens to it

| Area | A | B | Proposed | Decided by |
| --- | --- | --- | --- | --- |
| GL of another process | A17 | B01, the same file | take one, author krokosik | done |
| Finish before queueing | A18 | B11, the same file | take one, author krokosik | done |
| Presenter thread | A19, adapted from B12 | B12 | the core, which is A19 with the defects of both fixed; credit krokosik | measured: cycles 22 of 22 against 2 of 22; one session each in Inventor |
| Order and visibility of GPU areas | released v3, A01, A09 | B02, B03 | **write one solution.** Start from v3 and A01 (order across processes); add from B02 "fully covered is hidden" and from B03 "only the current picture of a window"; v3, A01, A09, B02 and B03 complement each other, none replaces another. A09 goes only if transitions between surfaces were measured without it | both references with both programs, K1 probes |
| Clipping of partly covered GPU areas | A02, A03, A10, A11 | none (B02 only hides whole ones) | keep A, port on top of the row above | client-clip and vk-clip probes, AutoCAD drawing switches |
| Owned windows: menus, panels, shadows | A05, A07, A08 | B04 | one rule, starting from B04 with winewayland-nearest-visible-owner. A05, A07 and A08 only where their probes still fail. Their probes stay as regression tests in any case. A08 has a known activation regression | popup, modal and cancel probes; Extrude, command line, Open/Cancel |
| Dialogs with a caption stay above their owner | none | none | **new**, reported 2026-12-27: tell the compositor the owner, xdg_toplevel_set_parent(). Own patch, and first a test with a visible, a hidden and a changed owner. Neutron has one, taking it is the maintainer's decision | the test; constraints and Animate Results in Inventor |
| Moving such a window without a repaint | A06 | inside of B04 | take B04's, keep A06's probe as a regression test | the move probe |
| Maximized size and work area | A12, A13, A14 | B10 | take B10. A12 and A13 are experiments for 96 DPI with a size given by hand, they stay as a record. A14 see the next row | max-frame probe with its Windows results; AutoCAD's white strips |
| Resizing by dragging the edge, white strip after Restore Down and maximizing | A14, only a trial | open | no general fix yet. **The maintainer asks for the one from AutoCAD.** It can't be taken as it is: A12 and A14 do something only at 96 DPI and with `WINUM_WORK_RECT` set by hand, Inventor runs with 144. What A14 does (frame of a maximized window outside of the work area) has to be written in general, first in this row. A14 restored it in AutoCAD in the original 96 DPI trial, so it stays as the measured reference that a fix is compared with | 9b6b87c with A14, window-report.py, then a probe |
| Cursor of another process | released v4 | B05 | keep the released one, B05 omitted | its test; unsupported shapes separately |
| Deadlock at a scale change | inside of released v3 | B06 | drops out again when v3 is back | source |
| Fullscreen, captions, first scale | none | B07, B08, B13 | take B | probes, two monitors with different scale |
| Layered windows (WPF) | none | B09 | take B | alpha and resize at 100% and 125% |
| Palette broadcast | A04 | none | keep A, own review | its test |
| Delete key | A15, A16 | none | keep A16, which made Delete work in AutoCAD; A15 alone did not. A15 goes only if A16 without A15 was tested and Delete still works | probe, AutoCAD, active composition, real IME |
| Speed of DIM text | A20 | none | keep A, own review | text tests, AutoCAD DIM |
| Line breaks and width in EDIT | A21, A22 | none | keep A, own review | L1 on Windows |
| B14 | | B14 | replaced by B04 in the pull request itself | done |

C, needed whatever is chosen above: server-keyed-mutex-handle-owner-v4, server-keyed-mutex-64bit-key, server-d3dkmt-fence-waiters,
win32u-swapchain-host-exit-v5, win32u-swapchain-orphans-v6, win32u-swapchain-post-failure-v2, win32u-remote-gl-hidden-swap, win32u-rgb10-framebuffer,
win32u-egl-required-driver, win32u-swapchain-acquire-context, win32u-gl-resize-keeps-frame-v2, win32u-gl-foreign-window-v2, win32u-swapchain-own-images-v2, win32u-d3dkmt-failed-create, winewayland-window-shape-input. winewayland-nearest-visible-owner-v3 goes with B04.

Dry runs with zero fuzz on the pr14-core tree, each patch alone (A20–A22 one after another): A04, A12–A16, A20–A22 apply. A01–A03, A05–A08, A10 and
A11 do not, A09 neither; they need work by hand. A patch that applies is not yet a patch that works.

Neutron: a source of test cases, see [the comparison](external-comparison.md). Look into it when a row above has no
good solution on either side (edge resizing, stacking with many children). Its maintainer agreed with ours on 2026-12-26 that
public patches may be used both ways, under their license (LGPL-2.1-or-later) and with their authors named, and that standalone regression tests are
exchanged. Taking code is still a decision of the maintainer for each patch. The Wine builds stay separate, and this
plan does not change. AutoCAD 2027 is reported to work in Neutron already. First test: [dxgi-dirty-rects](../wine-repro/win32u-keyed-mutex-owner-exit/review-v7.md#neutron-dirty-rectangles).

## Order of work

1. Done: pr14-core-6 in Inventor, the Home page is right. The stutter of the first rectangle is fixed in pr14-core-7 (winewayland-window-shape-input). From here no new fixes for single symptoms; new findings go on the list.
2. Review of C.
3. Baseline, no code: both references (9b6b87c and pr14-core-7) with **both** programs and the same short list of
   steps. This shows which side solves what, instead of guessing from descriptions.
4. Combined build in steps, each built and tested by itself on Wine 11.23:
   1. C with B07, B08, B09, B13, and the independent A04, A15 with A16, A20–A22. Its base is one chain:
      A17 (= B01) lets a window have pictures of another process at all, A18 (= B11) finishes a picture before it is queued, and A19 is
      the presenter in the core that takes it. B12 stays out, the core replaces it. The presenter of the core is written for
      the stacking order of v3, A01 and A09, so these are in this step too, as in the build core. (On pull request 14 it is an adapted one that relies
      on B03, which needs B02.) Each step says which of the two it has;
   2. order and visibility;
   3. clipping;
   4. owned windows, with the dialogs that go behind their owner;
   5. maximized size, then edge resizing.
5. Both programs on the whole build, KDE/AMD and krokosik's Hyprland/NVIDIA. It must not be worse than either reference.
6. Review of the whole, then the same series on Wine 12.0. Only after that a decision about patches/series and a release.

The combination is made on 11.23, because both references are 11.23 builds: a difference is then caused by the combination
and not by a new Wine. This replaces the earlier idea to add the rest of pull request 14 only on 12.0.
