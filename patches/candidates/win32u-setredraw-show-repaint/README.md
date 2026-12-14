# Paint a hidden top-level window that its style makes visible

Candidate, not in `patches/series`: its Windows values (L1) and the cross
review are still open.

## Problem as the user saw it

Autodesk Inventor 2027.2: opening an assembly whose project has several
files with the same name shows "Non-Unique Project File Names" as a white
window. Only its "Other" button is drawn; the message, the list of
locations and the disabled OK button are missing. Forcing a redraw from
outside (`RedrawWindow` with `RDW_INVALIDATE | RDW_ALLCHILDREN`) draws the
whole dialog correctly; an X expose does not, because Wine's window
surface itself is empty.

## Cause

A `+win,+x11drv` trace of Inventor (test copy of the prefix, KDE Plasma 6,
Xwayland): nothing calls `ShowWindow` for the dialog. While it is hidden,
Inventor sends it `WM_SETREDRAW(FALSE)` (seen as
`RedrawWindow(RDW_VALIDATE | RDW_ALLCHILDREN)` from `DefWindowProc`), fills
the list, and `WM_SETREDRAW(TRUE)` sets `WS_VISIBLE`. MFC's modal loop then
sees a visible window and does not show it again.

In Wine, `set_window_style_bits()` (and `set_window_long_internal()` for
`SetWindowLong`) call `update_window_state()` when `WS_VISIBLE` is set.
For a top-level window that replaces the dummy surface with a real one and
the X11 driver maps the window, but `update_window_state()` passes
`SWP_NOREDRAW`, so the server invalidates nothing. The window appears with
an empty surface and neither it nor its children receive `WM_PAINT`.
Upstream Wine (master, 2026-12-14) has the same code.

## Fix

`update_window_state()` notes whether the window had no real surface of
its own (dummy or none) and gets one now; only then, after
`apply_window_pos()`, it invalidates the window and its children
(`RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN`). Windows that
are already on screen keep their surface and are not touched, so
`WM_SETREDRAW` FALSE/TRUE on a visible window still leaves the redraw to
the application; child windows are not affected.

## Wine test

`dlls/user32/tests/win.c`, `test_setredraw_hidden_toplevel`: a hidden
captioned popup with a visible child, made visible by `WM_SETREDRAW`
FALSE/TRUE and by `SetWindowLong`; the window and the child must have an
update region and get one `WM_PAINT` each. Control: a visible window with
`WM_SETREDRAW` FALSE/TRUE gets no update region.

The expected values are **not measured on Windows yet**. They follow
from Inventor drawing this dialog on Windows; the MEASURE program in
`docs/wine-repro/win32u-setredraw-hidden-toplevel` measures them. If
Windows differs, the test is wrong and the patch with it.

## Validation

| Level | Result | Date |
| --- | --- | --- |
| L0 | official `wine-11.23.tar.xz` (SHA-256 checked) + `patches/series` of winum-11.23-1 + this patch, `--fuzz=0`; built x86_64 and i386 (WoW64) locally with clang as the PE compiler (no MinGW on that machine) - CI build pending | 2026-12-14 |
| L1 | pending: `measure.c` and the user32 `win` test on the offline Windows 10 VM | - |
| L2 | user32 `win`, `msg`, `dce`, paired (winum-11.23-1 vs + candidate, same prefix and desktop): the 6 new checks fail without and pass with the patch; no new failures (see below) | 2026-12-14 |
| L3 | `docs/wine-repro/win32u-setredraw-hidden-toplevel`: without the patch no update region and no WM_PAINT in the four hidden cases; with it the window and child are painted once; the visible control case is unchanged | 2026-12-14 |
| L4 | Inventor 2027.2, Graphics driver DirectX 12 (vkd3d-proton), Intel iGPU, copy of a user's prefix in a hidden KWin (Xwayland, scale 1.5): "Non-Unique Project File Names" drawn complete on first show; the following "Resolve Link" dialog drawn. Maintainer's smoke test (start, part, assembly, drawing, save/reopen, restart) pending | 2026-12-14 |
| L5 | - | - |
| Cross review | pending (second assistant) | - |

### L2 details

Machine: CachyOS, KDE Plasma 6 Wayland, hidden KWin (`kwin_wayland
--virtual --xwayland`, scale 1.5, Intel iGPU), fresh prefix.

user32 `win`: winum-11.23-1 15 failures, with the candidate 7. Gone: the
6 new checks (lines 11299/11301/11304, both contexts) and the two
`transparent window` hit-test checks (10942/10943, mouse position on the
hidden desktop - they also vary between runs without the patch). Present
in both runs: activation/foreground checks 11827-11877 (focus on the
hidden KWin desktop), only the handle values differ.

user32 `msg`: 0 failures without and with the candidate (30688 and 30687
checks; the second `win` run of each side: 18 and 6 failures, the same
pattern as above). user32 `dce`: 212 checks, 0 failures on both sides.
