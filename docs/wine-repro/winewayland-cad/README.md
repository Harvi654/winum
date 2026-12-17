# Wine's Wayland driver (winewayland) for AutoCAD and Inventor

## Where the investigation stands

| Area | Result |
| --- | --- |
| Local client z-order (issue 6) | [V3](https://github.com/Harvi654/winum/blob/topic/winewayland-client-subsurface-zorder/docs/patches/winewayland-client-subsurface-zorder.md) matched Windows A/B/B and passed physical KDE L3/L4. AutoCAD orbit and zoom work. Inventor orbit also worked on the matched baseline. |
| Foreign cursor (issue 8) | [Cursor v4](https://github.com/Harvi654/winum/blob/144ea4e5aedb584794ced4f9b818ab5baf76158a/docs/patches/win32u-cursor-foreign-process.md) restored visibility over Start and Home. Both fixes are in the 11.23-2 collection at `144ea4e`. |
| Embedded content (issue 3) | [WebView2 by presentation path](https://github.com/Harvi654/winum/blob/topic/winewayland-webview2-research/docs/wine-repro/winewayland-webview2/README.md). AutoCAD's default Vulkan path remains blank. Forced GL rendered Start. Inventor Home uses a separate GDI path. |
| Remote GL order | [Trial e01445d](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md) restored drawing and Start transitions. Held for stale pixels and pauses. |
| Still separate | Owned popup geometry, individual hover and cursor states, Inventor UI problems and the selection stall require their own checks. |

The dated sections below record each build's behavior. The issue numbers
refer to the original observations, before the fixes.

## Why

Under the X11 driver (XWayland), Vulkan in a child window - the drawing
area of AutoCAD and Inventor - is rendered off screen and copied to the
window after the host present; the copy can take the previous frame, so
AutoCAD's wheel zoom stops until the next mouse move with DXVK and
vkd3d-proton
([`winex11-vulkan-offscreen-present`](https://github.com/Harvi654/winum/blob/8bae910862ba32ade7b91f790293883d5aa8603e/docs/wine-repro/winex11-vulkan-offscreen-present/README.md),
candidate `patches/candidates/win32u-vulkan-offscreen-present-wait/`,
v1-v7, not in the series). winewayland gives the child window's Vulkan
surface to the compositor as a `wl_subsurface` (desync,
`dlls/winewayland.drv/wayland_surface.c`), so no copy is made. The native path
avoids the X11 copy timing problem for local children.

Like the X11 driver, the Wayland driver has no Windows counterpart:
patches for it are validated with reproducers and a written reason
(`l3-only`, AGENTS.md), plus L4 in both programs.

## Earlier results (Inventor)

In the Inventor repository, `docs/arch-hyprland.md`, "Native Wayland
summary": 2026-10-26, 2026-11-07, and 2026-12-03 with winum-11.23-1 -
the Home page (WebView2) is not drawn, dialogs are abnormal, dimension
values could not be typed. The same night, neutron-wine 11.10-231
(<https://github.com/Nico-LaFoucate/neutron-wine>, Wine 11.10 with
Wine-Staging and wine-tkg, LGPL-2.1-or-later, 86 Wayland driver patches)
drew dialogs much better and took dimension values; Home still not
drawn. Only 12 of its Wayland patches applied to vanilla 11.23. Also
`docs/wine-repro/winewayland-cross-process-gdi/` (Inventor repository,
Wine bug 58921) and `docs/wine-repro/winewayland-inventor/` here.

## AutoCAD 2027.1.1 on winewayland (2026-12-09)

Maintainer, KDE Plasma 6 Wayland, RX 9060 XT; copy `/mnt/nvme/acad-wl`
of the AutoCAD test prefix with `HKCU\Software\Wine\Drivers`
`Graphics=wayland`; DirectX 12 through vkd3d-proton 3.0.1-winum-1.

| # | Symptom | Wine | Interpretation or follow-up |
| --- | --- | --- | --- |
| - | wheel zoom completes by itself (the X11 problem does not occur) | 11.23-1 | Vulkan subsurface, no copy |
| - | assert `index < root_signature->parameter_count` at the start of an orbit | 11.23-1 | not Wayland: 11.23-1 lacks `d3dcompiler-blob-part-root-signature` (in 11.23-2) |
| 1 | crash: `wl_subsurface#47: error 0: no parent`, then `wayland_read_events_thread Failed to read events from the compositor, terminating process` | 11.23-1 | a subsurface whose parent surface is gone |
| 2 | after Open, the previous drawing stays drawn over the new one; minimizing does not help | 11.23-1 | stacking or hiding of the old Vulkan subsurface |
| 3 | Start page (embedded browser) not drawn, grey | 11.23-1 | foreign Vulkan client under default AutoCAD settings, distinct from Inventor GDI |
| 4 | command line disappears when the mouse moves over it | 11.23-1 | layered (translucent) window over the drawing area |
| 5 | the dynamic input box (size and coordinates while drawing a circle) flickers | 11.23-1 | tooltip or layered window over the Vulkan subsurface |
| 6 | orbit (Shift + wheel button) shows no intermediate frames: the view jumps once after the buttons are released; ViewCube edge clicks change the view in one jump after about 1 s | 11.23-2 trial | see the raised and nested controls below |
| 7 | `Wayland compositor doesn't support optional zwlr_data_control_manager_v1 (clipboard functionality will be limited)` | 11.23-1 | KWin lacks the protocol; copy and paste to be checked |
| 8 | `wayland_pointer_update_cursor_buffer Failed to get icon info for cursor=...` | 11.23-1 | foreign cursor lookup, see L4 below |

## Issue 6 measurements (2026-12-09, Wine 11.23-2 trial without the present fix, DirectX 12)

- `+fps`: vkd3d-proton's queue presents 22-25 frames per second during
  a 5 s orbit; AutoCAD renders while the buttons are held.
- `WAYLAND_DEBUG=client` (7.9 MB, filtered summaries only): the toplevel
  surface (`wl_surface#55`, Wine's GDI window surface) gets
  `attach`/`damage_buffer`/`commit`, among them damage of the drawing
  area (1920x850, 12 times; 1920x854 once). Vulkan surfaces show the
  pattern Wine `set_input_region`+`commit`, then `attach`,
  `damage_buffer` of the full buffer and `commit` - but only small ones
  (`wl_surface#137`, 72x48 and 240x48; others 1280x128). No surface
  receives buffers of the drawing area's size: during the orbit the
  drawing's frames do not reach the compositor as a Vulkan subsurface.
  The drawing area is updated only through the toplevel's GDI surface,
  rarely.
- Hypothesis: AutoCAD's DirectX 12 drawing area does not present to a
  Vulkan surface of its window (for example a composition swap chain or
  an offscreen path that ends in GDI), so under winewayland its frames
  appear only when the toplevel's window surface is flushed. To check
  with `+waylanddrv` (client surface creation, attach and detach for the
  drawing window) and vkd3d-proton's swap chain creation (window or
  composition).

## neutron-wine 11.10-243 on a copy (2026-12-09)

neutron-wine 11.10-243 (release of 2026-12-07, tarball SHA-256 checked
against its `.sha256`), copy `/mnt/nvme/acad-wl-neutron` of the Wayland
prefix, DirectX 12, `WINEDEBUG=+timestamp,+fps,trace+waylanddrv`,
`VKD3D_DEBUG=info`:

| # | Under neutron-wine |
| --- | --- |
| 1/2 | AutoCAD ends (exit code 9) when a second drawing is opened while one is open |
| 3 | Start page still not drawn |
| 4 | command line fine, typing and running commands work |
| 5 | the dynamic input box does not flicker |
| new | the Open dialog's file list is black (to check under winum) |
| - | assert at the start of an orbit (neutron-wine has no `d3dcompiler-blob-part-root-signature`) |

So neutron-wine's driver patches fix the translucent windows over the
drawing area (4, 5) - a guide for our own fix - but not the crashes when
drawings are opened or the Start page. vkd3d-proton creates its swap
chains for windows (1916x821, 1916x854, ...), not for composition; the
window `0x501be` had its client surface destroyed and created again seven
times in that run.

## Issue 6: where the drawing's surface stands (2026-12-09, winum trial)

`trace+waylanddrv` (winum 11.23-2 trial, `acad-wl`): the drawing window
`0x5018c` has a client surface, reconfigured as a subsurface of the main
window `0x500cc` at (0,186)-(1920,1007) - 1920x821, the size of
vkd3d-proton's swap chain - on nearly every present, from the window's
thread and from vkd3d-proton's present thread
(`wayland_client_surface_update` 6858 times, `wayland_surface_reconfigure_client`
6376 times in the run). Attachment alone did not establish the visible order. `present-drag-vk.c` separates it
from AutoCAD: while the left button is held, the colour changes every
50 ms from a timer.

Also seen: under neutron-wine owned and popup windows are placed right
(AutoCAD's application menu; in Inventor the Extrude and other dialogs,
2026-12-03): issue 9, placement of owned and popup windows, probably the
same driver area as 4 and 5.

## Issue 6: a layered window is redrawn during every orbit (2026-12-09)

`present-drag-vk.c` under winewayland: with the left button held, the
child and the top-level window change colour on every timer tick, so a
plain drag over a Vulkan child is not the cause.

AutoCAD on `acad-wl` (winum 11.23-2 trial, DirectX 12,
`WINEDEBUG=+timestamp,trace+win,trace+waylanddrv`): open a drawing, rest,
orbit, release, rest, close; summarized with `orbit-windows.py` (window
titles are not printed). `WAYLAND_UpdateLayeredWindow` and
`WAYLAND_SetLayeredWindowAttributes` have no trace in winewayland, so the
script reads win32u's `NtUserUpdateLayeredWindow` instead.

- `0x103f4`, a WPF window (`HwndWrapper`, `WS_EX_LAYERED`, style
  `0x02080000`) owned by the main window `0x500cc`, lives from opening
  the drawing until it is closed and gets an occasional
  `UpdateLayeredWindow`.
- At every orbit AutoCAD creates a second WPF window owned by `0x103f4`
  (`WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE`, `WS_POPUP`), shows
  it, calls `UpdateLayeredWindow` on it about 60 times a second for as
  long as the button is held (169 calls in seconds 32-35, 153 and 179 in
  the next two orbits), then hides and destroys it.

So during the orbit two layered owned windows sit over the drawing.
winewayland makes an owned window a subsurface of its owner, placed
above the owner's client (Vulkan) subsurface
(`wayland_surface_reconfigure_subsurface`), and layered windows get
ARGB buffers. Hypothesis: the drawing's frames are hidden or held back by
these layered subsurfaces; the same class as issues 4 and 5, which
neutron-wine fixes. 
Sizes from the same log (`WAYLAND_WindowPosChanged`, screen coordinates):
`0x103f4` is a strip about 1155x28 at the lower edge of the drawing area
((383,979)-(1538,1007) and (383,1012)-(1538,1040)) - by position and
size AutoCAD's floating command line, the window of issue 4. The orbit
popup is 70x48, then 366x16-48, at (441,932), just above the command
line and over the drawing area. They do not cover the drawing, so
"hidden under an opaque layer" is ruled out; what is left is a side
effect of the updates: every `UpdateLayeredWindow` goes through
`WAYLAND_WindowPosChanged` (191 calls in one orbit), and
`wayland_surface_reconfigure_subsurface` repositions the subsurface,
places it above the owner's client subsurface and commits the owner's
surface.

`present-drag-vk.c layered` (2026-12-09) adds the same two windows: a
layered strip owned by the top-level window over the lower edge of the
swap chain window, and while the button is held a layered popup owned by
the strip, redrawn with `UpdateLayeredWindow` every 16 ms. If the colour
stops changing with `layered` and keeps changing without it, issue 6 is
reproduced without AutoCAD.

Result (2026-12-09, winum 11.23-2 trial, KDE Plasma 6, `acad-wl`):
`child`, `child layered` and `top layered` all change colour while the
button is held (143 and 147 `UpdateLayeredWindow` calls per drag). The
layered windows alone do not stop the frames. The next measurement used `wl-commits.py` to count dmabuf
attaches, commits and frame callbacks (`WAYLAND_DEBUG=1`).

Result (2026-12-09, AutoCAD on `acad-wl`, two orbits, `wl-commits.py`):
during both orbits (seconds 23-26 and 40-43) no dmabuf buffer is
attached to any surface; the drawing's buffers come again only after
the release (17 attaches in one second on `wl_surface#39`, 1920x821).
Meanwhile `wl_surface#33` gets about 60 commits a second without a new
buffer. That run did not identify a separate orbit surface.
A later trace captured buffers on a different child (`#139`).

`#33` is the command line strip (`0x103f4`), a subsurface of the main
window's surface `#55`; `#38` is the orbit popup (70x48), a subsurface of
`#33`. Every popup update sends `set_position` and `place_above` for the
popup, a commit of `#33`, then the popup's shm buffer and commit - the
60 commits a second are the popup, which `present-drag-vk layered`
showed to be harmless. The drawing's Vulkan surface is `#39`, a
subsurface of `#55`. The absence of buffers on `#39` alone says nothing
about another child's swapchain.

### Cause of issue 6 found: a new child's Vulkan subsurface is stacked under the old one (2026-12-09)

`present-gaps.py` (`WINEDEBUG=+timestamp,trace+waylanddrv,trace+fps`,
`WAYLAND_DEBUG=1`): the presenting threads never block inside the host
`vkQueuePresentKHR`; they are silent between presents. Pointer events
reach the process during the orbit (95 `wl_pointer.motion` between the
middle button's press and release; the maintainer moved the mouse only
at the start of the 5 s hold, Shift + middle button).

Between press and release:

- AutoCAD creates a new child window (`0x30030a`, 1920x821, the size of
  the drawing view), shows it, and vkd3d-proton creates a new swap chain
  on it (`dxgi_vk_swap_chain_init: Creating swapchain`).
- Its client surface is a new `wl_surface#139`, made a subsurface of the
  main window's surface `#55`, and placed with
  `wl_subsurface#51.place_above(wl_surface#55)` 85 times; the drawing
  view's existing client subsurface gets the same
  `place_above(wl_surface#55)` 11 times.
- Mesa attaches 40 Vulkan buffers to `#139` during the orbit and none to
  the drawing view's surface.

`place_above(parent)` puts a subsurface directly above its parent, that
is below all its siblings. `wayland_surface_reconfigure_client` does this
for every client surface on every reconfigure, so the stacking of client
subsurfaces follows the order of the last reconfigures, not the Win32
z-order. The orbit is rendered, but into a subsurface under the drawing
view's subsurface, which keeps showing the last frame; after the release
AutoCAD destroys the orbit window and redraws the drawing view with the
final view - the "jump".

The decisive comparison is the HWND relationship and order. Creation
time alone does not determine which sibling should cover the other.

Reproducer: `present-stack-vk.c` - child A (red) and, on Space or a
click, child B with the same rectangle and its own swap chain (green and
blue every 50 ms). Mode `auto` reads the screen and
prints which child is visible.

Result under winewayland (2026-12-09, winum 11.23-2 trial, KDE Plasma 6,
`acad-wl`): the area stays red while B presents, after every press of
Space - B's frames are hidden under A. Windows reference (`present-stack-vk auto`, dual boot, Windows 10,
AMD Radeon RX 9060 XT, 2026-12-09; exe SHA-256 `1289b687...eb268c`):

    before B: screen at the centre shows A (red)
    child B ... created on top of child A ...; top of the z-order: A
    with B: screen at the centre shows A (red) (rgb 204,26,26)

On Windows too the second child, created later, ends up *below* the
first one in the z-order (`GetWindow(top, GW_CHILD)` returns A), and A
stays visible. So winewayland's result for this program matches
Windows: `present-stack-vk` as written does not show a bug, and the
"newer child under the older one" explanation of issue 6 is not proven.
What is still true from the AutoCAD trace: the orbit is rendered into a
new child window's surface (`#139`) during the orbit and does not show.
The next two placements test explicit ordering and parentage.

Window positions during the orbit (same log, `WAYLAND_WindowPosChanged`
and `wayland_client_surface_update` between press and release): the
orbit window `0x30030a` (1920x821 at (0,0) of its parent) gets
`after 0x1` (HWND_BOTTOM) with flags `0x10`, then `0x1857` (shown);
its client surface is updated 84 times; `0x50304`'s client surface 11
times. Moved to the bottom of its siblings, the orbit window can only be
visible on Windows if it is not a sibling of the drawing view but a child
of a window under which it is drawn - e.g. a child of the view window.
winewayland places a child's client subsurface above the top-level
surface like any other, so it can end up under its own parent's client
subsurface. `present-stack-vk` got two more placements to compare with
Windows: `raise` (sibling, then HWND_TOP) and `nested` (B a child of A).
`present-stack-vk manual raise` and `manual nested` under winewayland
(winum 11.23-2 trial, KDE Plasma 6, exe SHA-256 `33a689b0...28864a9f`,
run 48201092660, 2026-12-09): red only in both - B, raised to the top of
the z-order or a child of A, never shows.

Windows reference (`present-stack-vk auto raise` and `auto nested`, dual
boot, Windows 10, AMD Radeon RX 9060 XT, same exe `33a689b0...28864a9f`,
2026-12-09):

    raise:  ... (raised with HWND_TOP); top of the z-order: B
            with B: screen at the centre shows B (blue) (rgb 26,51,229)
    nested: child B ... created as a child of A ...
            with B: screen at the centre shows B (blue) (rgb 26,51,229)

**Deviation confirmed:** on Windows a Vulkan child window raised to the
top of the z-order, and a Vulkan child window inside another one, are
shown over the other window's frames; under winewayland both stay hidden
under it. The plain sibling case (B created below A) shows A on both, and
must stay that way. The placement results establish the driver defect independently
of AutoCAD's exact orbit window parentage.

AutoCAD's window tree (first orbit trace, `parents.awk`): each drawing
view is an `ACADDM_CHILD_DXGI_FLIP_MODE_VIEW_CLASS` window (style
`0x5e000000`) inside an MFC view (`Afx:...:28`, `0x56300000`), inside the
MDI child (`Afx:...:b`), inside `mdiclient`, inside the main frame
`AfxMDIFrame140u`; three such views in that run. The `#c0ba` windows
(`0x6cf0000`, no parent, each with one `#c0bc` child) are hidden
top-level windows. In that run no new view window appeared during the
orbits; in the later run (without `trace+win`) the orbit window
`0x30030a` did, so its parent is still open.

Fix direction (own code, `l3-only`: the Wayland driver has no Windows
counterpart; Windows behaviour from `present-stack-vk auto`): place the
client subsurfaces of one top-level window in the Win32 z-order of their
windows (lowest first, each above the previous one), and owned popups
above the topmost client subsurface. The physical checks below also cover layered windows and dynamic input.

## Candidate for issue 6: winewayland-client-subsurface-zorder (2026-12-09)

Branch `topic/winewayland-client-subsurface-zorder`, folder
`patches/candidates/winewayland-client-subsurface-zorder/`, page
`docs/patches/winewayland-client-subsurface-zorder.md`. Client subsurfaces
of a toplevel are stacked in painter's order of their windows (bottom
sibling first, each window below its own children), owned windows'
subsurfaces above the topmost one; redone only when a stacking serial
changed. Trial build: `test-run/winum-11.23-2-wayland-zorder-trial` (the
11.23-2 trial series plus the candidate).

Automated check without a desktop: `wl-stack.py` replays the subsurface
requests of a `WAYLAND_DEBUG` log of `present-stack-vk auto` and says
which child's subsurface is higher at B's last frame;
`scripts/test-wayland-zorder.sh` (topic branch) runs the three placements
under a headless Weston with lavapipe. Local result (Wine 11.23 + trial
series, x86_64, Weston 13, llvmpipe):

| B placed | Windows 10 | vanilla | candidate |
|---|---|---|---|
| created after A | A | A | A |
| `raise` | B | A | B |
| `nested` | B | A | B |

Vanilla matches the KDE observation above, the candidate matches Windows.
See [the completed handoff](HANDOFF-zorder.md) and physical results below.

## L3/L4 of the z-order candidate v2 (2026-12-09)

Candidate `patches/candidates/winewayland-client-subsurface-zorder/` v2
(`topic/winewayland-client-subsurface-zorder` `6efac66`), trial build
48222530332 (winum 11.23-2 + candidate), KDE Plasma 6 Wayland,
`acad-wl`, AutoCAD 2027.1.1 on DirectX 12 (vkd3d-proton).

Reproducers (L3): `present-stack-vk manual` A stays visible; `raise` and
`nested` show B while it presents and A again after it is removed - all
three as on Windows. `present-drag-vk child layered` keeps updating
(110, 60, 52 `UpdateLayeredWindow` calls per drag).

AutoCAD (L4):

| # | Issue | With v2 |
|---|---|---|
| 1, 2 | crash / old drawing over the new one when opening another drawing | opens, switching between drawings works; no `no parent` or protocol error in the log |
| 3 | Start page | now all white (was grey); not compared with the baseline yet |
| 4 | command line | hover OK; after clicking into it a translucent copy appears in the middle of the screen, and typing goes there too; after some step it stopped and typing worked normally; after closing all drawings and Open on the Start page the copy appeared in the middle again |
| 5 | dynamic input box | no flicker (circle, line) |
| 6 | orbit | works, zoom works |
| 9 | popup placement | the application menu (A button) opens in the middle of the screen |
| 10 (new) | Delete with a selected line | activates the command line, nothing is erased; erasing through the context menu works. Not yet checked on the baseline or X11 |

The maintainer: drawing feels as fluent as on Windows. The Open dialog
draws normally (its list was black under neutron-wine).

The command line copy and the application menu in the middle are the
placement of owned popups (issue 9), not the stacking of client
subsurfaces; neutron-wine's placement work is the guide there.

## L3/L4 of the z-order candidate v3 (2026-12-09)

Candidate v3 (`6e474cb`, trial build 48250110677), same setup as v2
(KDE Plasma 6 Wayland, `acad-wl`, AutoCAD 2027.1.1, DirectX 12).

- Reproducers: `present-stack-vk manual` A, `raise` B, `nested` B (A
  again after B is removed) - as on Windows; `present-drag-vk child
  layered` keeps updating (6 to 93 `UpdateLayeredWindow` calls per drag,
  ten drags).
- AutoCAD: orbit and zoom work; dynamic input can be turned off and on,
  the coordinate box does not flicker; switching drawings, save, open
  and close work; no `no parent`, protocol error or `wl_subsurface` line in the log.
- Command line (issue 9, popup placement): at first it misbehaved; with
  the Save As dialog open its strip and history were drawn in the middle
  of the screen; after saving, typing worked and it stayed in place.
  When exactly it settles is not known.
- Start page: grey again, as on the baseline (white in the v2 run); the
  mouse cursor disappears over it, as seen before with WebView2 content.

Same as v2 apart from the Start page colour, which is not attributed to
v3 (WebView2 state varies between runs; see
[the WebView2 investigation](https://github.com/Harvi654/winum/blob/topic/winewayland-webview2-research/docs/wine-repro/winewayland-webview2/README.md)).

### Inventor 2027 L4 with v3 (2026-12-10)

Copy `inv-wl-zorder` of the maintainer's fresh 2027 prefix,
`Graphics=wayland`, trial build 48250110677 (v3), KDE Plasma 6.

| | DirectX 12 | DirectX 11 |
|---|---|---|
| Orbit | works | works |
| Home page | empty (WebView2) | same |
| Popups, Extrude dialog | Extrude dialog in the middle of the screen; it disappears after clicking to select the sketch; Extrude only finishes with Enter | same |
| Sketch rectangle | near the value boxes the yellow point leaves the cursor and jumps | same |
| Browser pane | no resize handle on its right edge; with the Extrude dialog open a faint vertical line appears that can be dragged, without effect | same |
| Frame Analysis | the UI is not repainted (ribbon and browser drawn twice, a white area) | the UI repaints normally |
| Main window | a white strip around Inventor that stays after restore and minimise | Inventor cannot be stretched over the desktop; maximise does not fill the screen, parts are hidden |
| CPU ray tracing | starts and runs | - |

Baseline on the same prefix copy (winum 11.23-2 trial `07e6450`,
`Graphics=wayland`, DirectX 12, 2026-12-10): orbit, the white strip,
the Frame Analysis repaint, the Extrude dialog and the browser pane
behave exactly as with v3 - none of them comes from the candidate, and
the candidate changes nothing for the worse in Inventor. Orbit works on
the baseline too, with DirectX 11 and 12 (the jumps seen on 2026-12-08
were on another build and setup). No `no parent`, protocol error or
`wl_subsurface` line in either log. Inventor L4 of v3: passed (no
regression). Popups, dialog placement and the
Home page were broken under winewayland before (2026-11-07,
2026-12-03, `Autodesk-Inventor-for-Linux` `docs/arch-hyprland.md`); the
DirectX 12 Frame Analysis repaint problem also occurs under X11 with
vkd3d-proton (#59, #64 there).

## Start page and cursor: two cheap measurements (2026-12-10)

AutoCAD on `acad-wl`, z-order v3 trial (48250110677),
`WINEDEBUG=+pid,+loaddll,+cursor`, about 5 s of mouse movement over the
Start page. Counts only.

- DirectComposition: `dcomp.dll` is not loaded by any process and there
  is no `fixme:dcomp`. Loaded graphics DLLs: `d3d11.dll` native (DXVK),
  `dxgi.dll` builtin and twice native (DXVK), `opengl32.dll` builtin
  twice, and WebView2's own `vulkan-1.dll` (Wine's builtin). This session showed no DirectComposition dependency.
  DLL loads alone do not identify the presenting HWND.
- Cursor: `warn:cursor:get_icon_ptr icon handle ... from other process`
  (80 times) and `err:cursor:wayland_pointer_update_cursor_buffer Failed
  to get icon info for cursor=...` (38 times). The process that has the
  Wayland pointer gets a cursor handle created by another process, cannot
  read it and hides the cursor - the cause of the disappearing cursor
  over the Start page, as neutron-wine found for Premiere.

A Wayland subsurface and its parent must belong to the same connection.
The [application trace](https://github.com/Harvi654/winum/blob/topic/winewayland-webview2-research/docs/wine-repro/winewayland-webview2/README.md) found 663 Vulkan client updates for
AutoCAD's embedded HWND 301bc. For Inventor Home it recorded 153 GDI
blits to HWND 4018e without a DC backing surface. The two applications
share a cross-process boundary and use different graphics paths.

`present-stack-vk foreign` (2026-12-10) checks the GPU form: B as in
`nested`, but B and its Vulkan swap chain belong to a second process
(the same program started with `helper`); `nested` is the same-process
control. KDE Plasma 6, exe SHA-256 `088663ee...270881803`, run
48439517925; the program is copied to `C:\` because `acad-wl` has no
`Z:` drive and the helper cannot be started from a `\\?\unix` path.

| Run | `foreign`: B of another process under A |
|---|---|
| XWayland (`winex11`), v3 trial, fresh prefix | B visible (green/blue), 59 presents |
| native Wayland, baseline `07e6450` | red only - B presents 44 times, never visible |
| native Wayland, v3 trial | red only - 52 presents, never visible |
| Windows 10 (dual boot, `auto foreign`, same exe) | **B visible** (green, rgb 26,178,26); `auto nested` control: B (blue) |

**Deviation from Windows confirmed** for the measured baseline and v3.
Windows 10 (AMD Radeon RX 9060 XT) and XWayland showed B. Native Wayland
did not. The later opt-in SHM proof showed green B but removal lagged.
It was shelved in favor of Wine's remote swapchain.

The helper did not exit within 5 s after its window was closed and was
terminated (exit code 99) in every run, on Windows too - a fault of the
test program, not of Wine: destroying a child window sends
`WM_PARENTNOTIFY` to the parent's thread in the other process, which is
blocked in `WaitForSingleObject` at that moment. The visibility observations precede teardown. The
[source change](https://github.com/Harvi654/winum/commit/9c5e863)
uses `MsgWaitForMultipleObjects` to pump messages. Bundle 48439517925
predates it. The separate CreateWindow error 1400 remains unclassified.

Where the foreign child's frames stop (2026-12-10, native Wayland
baseline `07e6450`, `WINEDEBUG=+pid,trace+waylanddrv`, `auto nested` and
`auto foreign`, counts per process):

| | process | `client_surface_update` | `reconfigure_client` |
|---|---|---|---|
| `nested` | the one process | 36 | 38 |
| `foreign` | parent (A) | 8 | 9 |
| `foreign` | helper (B) | 22 | **0** |

In the helper the client surface of B is updated on every present, but
`wayland_surface_reconfigure_client` never runs: B's Vulkan surface never
becomes a subsurface of anything, because the helper process has no
Wayland surface of B's top-level window (it belongs to the parent
process). The frames go to a `wl_surface` without a role, which the
compositor never shows. So the cross-process case is a missing
attachment, not a stacking or presentation problem.

## Foreign cursor candidate L4, AutoCAD (2026-12-10)

`win32u-cursor-foreign-process` v3 (`88d52f0`, trial build 48450161596),
`acad-wl`, KDE Plasma 6 Wayland, `WINEDEBUG=+cursor`, mouse over the
Start page for about 5 s.

- The cursor stays visible over the (still blank) WebView2 area and
  takes the page's shapes: arrow, and the hand over the Recent entries
  and other active elements.
- Clicks work on the invisible page: a recent drawing opens, the search
  box takes text.
- `Failed to get icon info for cursor`: 0 (baseline 38);
  `get_icon_ptr ... from other process`: 6 (baseline 80, the rest from
  other callers such as `NtUserSetCursor`, review P3.2).

So the page is laid out and takes input; only its drawing is missing
(the cross-process child surface, above).

Inventor Home (`inv-wl-zorder`, same build): the same - the cursor is
visible over the blank WebView2 area, changes shape, and clicks reach
the page; no `Failed to get icon info`, 20 `from other process`
warnings.

X11 regression check (AutoCAD on `acad-gfx`, `winex11`, same build):
cursor over the Start page, crosshair in the drawing, ribbon and menus,
command line - no difference noticed; no `err:cursor`, 12 `from other
process` warnings. L4 of the foreign cursor candidate: passed
(2026-12-10).

## Upstream remote OpenGL swapchain on the Start page (2026-12-10)

Wine 11.21 has a remote OpenGL swapchain (Rémi Bernon, e.g. `59ce420ef2`,
`350474f3c1`, `211974e398`, `930d6bc53d`, `29f5c42036`, `9a83616b23`):
when a window's root belongs to another process, the swapchain is
created in the root's process (`WM_WINE_SWAPCHAIN_CREATE`, 100 ms
timeout), images are D3DKMT objects, presentation is posted to the owner.
In 11.23 it is only used by framebuffer OpenGL surfaces - the generic
EGL driver or `EmulateModeset` - not by winewayland's own GL surfaces,
and Vulkan has no such path.

AutoCAD on `acad-wl`, cursor trial build, `WINEDEBUG=+pid,trace+d3dkmt`:

- `WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--use-angle=gl` alone: the
  WebView2 process creates 24 winewayland OpenGL surfaces (374 updates,
  0 reconfigures) and no remote swapchain - page grey, as before.
- Plus `HKCU\Software\Wine\AppDefaults\msedgewebview2.exe\X11
  Driver` `EmulateModeset=y`: the WebView2 process uses framebuffer
  surfaces ("Using experimental framebuffer OpenGL surface", 12) and
  14 `d3dkmt_swapchain_create_remote`; AutoCAD's process creates 4
  swapchains (1920x854) and releases 173 images while WebView2 acquires
  178 and queues 174 presents. The page turns from grey to white, but no
  content appears.

These counts establish remote activity. They do not measure image content.
In Wine 11.23, `create_opengl_swapchain` allocates GL texture storage and
calls `p_texture_export`. EGL can already share images on this path despite
the placeholder D3DKMT objects in `7ffaf92984`. Later resource allocation
and fd-export changes were unnecessary for the visible result below.

Diagnostic trial (`topic/win32u-remote-swapchain-dmabuf`, run
48585142143: 11.23 + z-order v3 + `win32u-remote-gl-trace`, 2026-12-10):

- Upstream `opengl32_test.exe opengl` on native Wayland with
  `EmulateModeset=y` (fresh prefix): did not finish (stopped with
  Ctrl+C after it hung); 7 + 7 + 28 failures, all foreign-process
  assertions in lines 5628-6118; every `glReadPixels` colour check read
  `0xdeadbeef` (nothing read). Remote swapchains are created, the owner's
  export and both imports report success (15, 5, 2 times `result=1`), but
  `glCheckFramebufferStatus` reports an incomplete framebuffer 56 times in
  the owner and in every producer.
- `visible-child` probe: exit 1, no sample, incomplete framebuffer twice.
- Windows 10 reference (offline VM, `visible-child`, x86_64 and i686,
  exit 0): green 0,255,0 at 300x187, then blue 0,0,255 at 380x227.

The failed synthetic draws do not establish why the earlier page
was white. A later format comparison is recorded below. The interrupted
upstream suite still has no identified blocking call.

AutoCAD with the same diagnostic trial (`trial.sh acad`: ANGLE on OpenGL
and `EmulateModeset=y` for `msedgewebview2.exe` only, 2026-12-10): **the
Start page is drawn** under native Wayland - first plain white, after a
while the full page (Recent thumbnails, Open/New, sort and search). The
buttons work, but hover states do not show (the page does not seem to
update after the first frames); the cursor is hidden over the page
(this trial has no foreign cursor patch). First visible WebView2 content
in AutoCAD under winewayland: the remote OpenGL swapchain path can carry
the page.

Summary of that run: the WebView2 GPU process created 33 remote
swapchains, acquired 184 images and queued 164 presents (sizes 1912x1044,
1920x892, 350x624, 350x648); AutoCAD's process exported 72 and imported
145 images and released 145; every export and import succeeded and no
incomplete framebuffer was reported (unlike the synthetic tests). Two
problems seen after the page appeared:

- After opening drawings and switching to the `Drawing2` tab, the
  Start page stays drawn over the drawing area (dimmed) - the remote
  swapchain's surface is not hidden when its window is hidden or covered.
- After a while AutoCAD stopped responding (greyed out) and KDE offered
  to terminate it.

In owner trace 48676761292 on `144ea4e`, all 34 applied painter lists
containing Home missed its local window data. The owner completed 708
swaps and releases. The page stayed above the drawing. This short run
did not reproduce the freeze.

## Remote child z-order candidate, AutoCAD L4 (2026-12-16)

`winewayland-remote-child-zorder` (`e01445d` on `topic/winum-11.23-2`
`144ea4e`, trial 48698137703), `acad-wl`, ANGLE on OpenGL and
`EmulateModeset` for WebView2 (`trial.sh acad`): `incomplete_fbo=0`.

- Fixed: after Open the drawing comes to the front without moving the
  mouse; the Start tab brings back a usable Start page while drawings stay
  open; switching between drawings works.
- A strip at the bottom of the window is not repainted: the status bar
  area stays dark, and with a drawing in front the Start page's bottom-left
  corner ("What's new") shows through below the drawing; minimise,
  restore and maximise do not repaint it.
- Opening the first drawing takes about 10 s (the second opens fast);
  closing takes 3-4 s per drawing; after closing all, opening one is slow
  again.
- A window selection (dragging the green area) cancelled with Esc makes
  AutoCAD stop responding for a while, with a few repaints, then it
  recovers; reproducible.

Same build, same prefix, **without** `EmulateModeset` and without the
ANGLE switch (2026-12-16): the Start page is blank as before, and
everything else is normal - opening and closing drawings at normal
speed, window selection with Esc without a hang, the bottom strip
repainted. Both remote GL and remote order
refresh were inactive.
This comparison cannot isolate the cost of either one.

With extra tracing, the strip was correct at first and stale after a
round trip through Start. First open took about 35 s, repeat opens
about 25 s, close about 9 s and Esc about 8 s. The longest acquire
(7342 ms) ended on chain destruction. No key timestamp connects it
to Esc. [Bounds and timing evidence](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md#kde-follow-up-2026-12-17)

## Synthetic follow-up and open checks

- Windows 10, both architectures, eight-phase `visible-child` showed
  red, then blue. Hide/show and cover/uncover changed the hit target
  without changing the blue center. Hidden swaps left it blue. The
  final redraw was green. Quiet pixels alone cannot validate visibility.
- The initial physical KDE runs selected 10/10/10/0 and hit incomplete
  producer FBOs. Explicit RGBA8 completed all eight samples with ten swaps,
  seven hidden drops and zero GL errors on both architectures. GetPixel
  was unavailable. The owner's oversized local red sibling crossed the
  frame. [Compare ancestor clipping independently](https://github.com/Harvi654/winum/blob/topic/winewayland-remote-child-zorder/docs/wine-repro/winewayland-remote-child-zorder/README.md#physical-rgba8-and-acquire-completion)
  before attributing the AutoCAD strip to the same cause.
- Paired Weston Vulkan and layered controls matched across builds.
  On physical KDE the layered run logged zero drag frames and the old
  foreign helper timed out, then a second creation failed with 1400.
  A zero parent exit does not validate those cases.
- Keep remote GL enabled on both sides when comparing owner latency.
  Align the input event with thread activity. Hover highlighting and the
  What's New cursor remain open.
