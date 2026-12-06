# winex11-unmanaged-before-map (candidate)

A captionless popup that is shown without activation stays a managed X
window in Wine, because every overlapped window gets `WS_CAPTION` at
creation and winex11 only ever switches a window *to* managed. DevExpress
menus in Vault Explorer 2027 (dark theme) are created that way and then
restyled to `WS_POPUP | WS_CLIPSIBLINGS` before their first show; under
KWin the managed menu ends up below KWin's own override-redirect shadow
window: the menu opens, but is invisible. The patch lets a window that was
never mapped become unmanaged when `X11DRV_WindowPosChanged` decides on
`SWP_SHOWWINDOW`. Original code, AI-assisted (Claude), LGPL-2.1-or-later.
Not submitted upstream. Contributed from
`Harvi654/Autodesk-Inventor-for-Linux` PR #8 (Vault), where the maintainer
asked for it as a separate winum candidate.

Not in `patches/series`. Applies after the five winex11 patches of the
series (`winex11-owner-managed-async`, `winex11-stale-map-activation`
included); checked on Wine 11.22 with `git apply --check`, 2026-11-17, and
on Wine 11.23 (winum-11.23-1's series) with `git apply`, no fuzz, hunks
offset by 3 to 96 lines, 2026-12-05. The surrounding 11.23 code
(`window_set_wm_state`, `window_set_managed`, `X11DRV_WindowPosChanged`)
was read again after applying: the flag is still set only on the
withdrawn-to-mapped transitions, and `window_set_managed()` still withdraws
and re-requests the desired state around the attribute change.

Taken over into this repository on 2026-12-05 from pull request #3 with
the contributor's commit kept as is (author Lukas10999). When it goes
into the series, the patch header gets the series' `From: Harvi654` line
and credits Lukas10999 by handle, as for `msxml3-replacechild-same-node`;
the contributor offered that in the pull request.

## What it changes

- `x11drv_win_data.was_mapped`: set on the first map request in
  `window_set_wm_state()`.
- `window_set_managed()`: switching to unmanaged is allowed while the
  window was never mapped (ICCCM: `override_redirect` may change on a
  withdrawn window; no `WM_STATE` change can be pending). The ERR for a
  mapped window is unchanged.
- `X11DRV_WindowPosChanged()`: on `SWP_SHOWWINDOW`, a managed window that
  was never mapped is re-evaluated with `is_window_managed()`. The desktop
  window, embedded windows and `Managed=N` are excluded.

v2 (2026-11-07), after a cross review by a second model: `was_mapped`
replaces the check of `wm_state_serial` and the pending WM_STATE, which
also matched a window that had been shown, hidden and withdrawn; the
exclusions above were added.

## Test

No `ok()` test: nothing visible to Win32 changes, only the X window's
override-redirect attribute, which user32's tests cannot see. The
reproducer `docs/wine-repro/winex11-unmanaged-menus/` creates the three
windows the way the menus are created and asks the X server (libX11
through ctypes) whether each is override-redirect or listed in
`_NET_CLIENT_LIST`. So this would be `l3-only` with that reason, the
maintainer's call.

## Validation (Wine 11.20, the Inventor project's `wine-11.20-6` series)

| Level | Result |
| --- | --- |
| L0 | builds in the Inventor project's Wine workflow (`wine-11.20-6` plus this patch) |
| L2 | `user32_test.exe win` and `msg`, twice each, unpatched vs patched: the same `win` lines fail with and without it (10689/10690 hit test through a transparent window, one varying focus block), `msg` clean in both. Table in the reproducer README. |
| L3 | reproducer: `menu` and `menu-layered` override-redirect with the patch, managed without; `caption` managed in both |
| L4 | Vault Explorer 2027 dark theme: every menu and context menu visible, also on a second open (contributor, KDE Plasma 6 / Xwayland, NVIDIA, 2026-11-07). Inventor 2027 unchanged in daily use since. |

## Plan on Wine 11.23 (2026-12-05)

1. Reproduce first, on the released `winum-11.23-1`: the reproducer in a
   throwaway prefix (`menu` and `menu-layered` expected managed), and
   Vault Explorer's dark-theme menus. Seen by the maintainer on
   2026-12-05 before the dark theme: the light-theme menus of Vault
   Explorer 2027 (32.0.71.0) open and are visible on unpatched
   `winum-11.23-1`, KDE Plasma 6 Wayland (Xwayland), AMD RX 9060 XT; the
   dark-theme setting needs a sign-in to a Vault server, which is being
   set up. Reproducer on `winum-11.23-1` (maintainer, 2026-12-05):
   `caption`, `menu` and `menu-layered` all managed - reproduced. Vault
   Explorer 2027 signed in to a Vault Basic 2027 server (Windows 10 Pro
   VM, online), dark theme: every menu from File to Help opens invisible
   (only a faint shadow outline), and clicks in Tools > Options land on
   the wrong controls - reproduced.
   L3 with the test build (run 47471068886): `menu` and `menu-layered`
   override-redirect, `caption` managed - passed.
   Vault Explorer with the test build on a copy of the prefix: every menu
   from File to Help, opened again, in Dark, Light and Classic - visible;
   the Theme list in Options opens and its clicks land right. One run of
   the test build on the original prefix only switched Vault's theme
   (same Wine version, only `winex11.so` differs).

L0 and paired L2 on Wine 11.23, `test-run/winex11-unmanaged-before-map-1`
at `3814490` ([run 47471020120](https://github.com/Harvi654/winum/actions/runs/47471020120),
vanilla against winum-11.23-1's series plus this patch, x86_64 and i386):
builds; user32 (the neighbouring suite) and win32u show no new failure
location; the only regressions reported are `ntdll time.c:460` on both
architectures ("USD SystemTime / NtQuerySystemTime are out of order", a
timing check in a DLL the patch does not touch), to be re-run as the
compare script asks before L2 is recorded as passed.

L4 (part), maintainer, 2026-12-05, test build on a copy of the Inventor
2027 prefix: Inventor 2027.2 with the Vault add-in signed in to the
server, a Vault project, check in, check out, check in (three versions),
Open from Vault, Vault Explorer started from Inventor; dialogs of the
Vault add-in (Check In Error, Project Folder Mapping, Select File From
Vault) draw and take clicks. Graphics: DirectX 12 repaints the Vault
panels wrongly, like Frame Analysis on DirectX 12 (Inventor #59/#64, not
this patch); DirectX 11 right. Still to do for L4: the general Inventor
smoke test (popups, marking menu, part/assembly/drawing, save/reopen,
restart) with this build, on DirectX 11.

### Seen with the test build, not yet compared (2026-12-05)

- **Options rows overlap in Dark and Light.** A freshly opened Options
  dialog in Dark or Light draws "Focus location for move operation" over
  "Show hidden files"; switching the theme inside the same open dialog
  redraws it right, and Classic is right at every opening. Without the
  patch the dialog cannot be opened in Dark or Light (the menus are
  invisible), so there is no comparison yet; in Classic both builds draw
  it right. Looks like DevExpress laying out its skinned dialog at the
  first show rather than the X window's state, but not shown.
- **Add Files dialog in Dark takes no clicks until it is resized** by
  hand (then OK, Cancel and the tree work). Without the patch, in
  Classic, it takes clicks at once. Not yet tried: the test build in
  Classic, and the released build in Dark (Add Files is on the toolbar,
  so it can be opened without the menus). Either can show whether the
  patch or the theme causes it; a `trace+x11drv` run filtered for
  `override-redirect` names the windows the patch switches.
- Not a Wine problem: Vault Explorer refuses to add an `.ipt` ("must add
  design files through the appropriate application") - the same on
  Windows; design files go in from Inventor.

The maintainer chose to record these and go on with the Inventor test
(2026-12-05); both comparisons stay open before the patch can go into
the series.
2. L0 and paired L2 on `test-run/winex11-unmanaged-before-map-1` (the
   series with this patch appended): user32 and win32u are the
   neighbouring suites for winex11.
3. Cross review by Codex (the patch and its v2 review were both Claude).
4. The maintainer's L3 (reproducer) and L4 (Vault Explorer dark theme,
   Inventor smoke test, graphics driver recorded) with a test build.
5. Marker: `l3-only` proposed (only the X window's override-redirect
   attribute changes, which user32 cannot see) - the maintainer's call.

## Open

- L2 on Wine 11.23 with the winum series (the runs above were on 11.20
  with the Inventor project's series, which is now archived).
- The maintainer's L4 in Inventor, and in SOLIDWORKS when it is worked on
  again (the DLL is shared).
- Whether a Wine bug report is worth filing: the behaviour is reproducible
  with the synthetic program alone.
