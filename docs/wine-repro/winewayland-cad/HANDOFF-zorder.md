# Handoff: winewayland - stack client (Vulkan) subsurfaces in the Win32 z-order

**Status (2026-12-09, 02:10):** confirmed against Windows with
`present-stack-vk` - see README, "Deviation confirmed". The tests are the
three placements of that program (below).

**Status (2026-12-09, later):** steps 1-6 done or running - candidate on
`topic/winewayland-client-subsurface-zorder`, trial build
`test-run/winum-11.23-2-wayland-zorder-trial`, results and open points in
the candidate's README; waiting for the maintainer's L3/L4 and Codex's
cross review.

## The problem

AutoCAD 2027 (DirectX 12 through vkd3d-proton) under Wine's Wayland
driver: an orbit (Shift + middle button drag) shows no intermediate
frames; the view jumps to the final position after the release.
Inventor 2027 shows the same kind of orbit (jumps about once a second).

Measured (README, "Cause of issue 6 found"): during the orbit AutoCAD
shows a new child window over the drawing view, of the same size, and
presents the orbit into a new swap chain on it. winewayland creates a
client surface for it, a `wl_subsurface` of the top-level window's
surface, and `wayland_surface_reconfigure_client()`
(`dlls/winewayland.drv/wayland_surface.c`) calls

    wl_subsurface_place_above(client->wl_subsurface, surface->wl_surface);

on every reconfigure of every client surface. `place_above(parent)`
puts a subsurface directly above its parent, below all its siblings, so
the stacking of client subsurfaces follows the order of their last
reconfigures, not the Win32 z-order. The orbit's frames reach the
compositor (40 dmabuf attaches during one orbit) but sit under the
drawing view's subsurface, which keeps showing the last frame.

Owned popups have the same rule in
`wayland_surface_reconfigure_subsurface()`: placed above the owner's
(single) client subsurface or the owner's surface.

Upstream Wine master (`00bebd7f54`, 2026-12-08) still has the same code.
winum's Wine version is 11.23 (`wine/version.env`).

## Reproducer (the test)

`present-stack-vk.c` in this directory, built by
`.github/workflows/build-measure-bundle.yml` with
`list=docs/wine-repro/winewayland-cad/measure.list`
(run 48199186912 built it). Child A (red, presented once) and, on Space
or a click, child B with the same rectangle and its own swap chain,
presenting green and blue every 50 ms; again removes B.

Usage `present-stack-vk.exe [auto|manual] [raise|nested]` (built by run
48201092660, exe SHA-256 `33a689b0...28864a9f`). Measured 2026-12-09:

| Placement | Windows 10 (dual boot, `auto`) | winewayland, winum 11.23-2 trial |
|---|---|---|
| (none): B a sibling created after A | A visible (B is below A in the z-order) | A visible |
| `raise`: B sibling, `SetWindowPos(HWND_TOP)` | **B visible** | A visible - wrong |
| `nested`: B a child of A | **B visible** | A visible - wrong |

The Windows runs are the maintainer's exception for Vulkan child-window
tests (dual boot instead of the offline VM, 2026-12-08). After the fix
all three rows must match Windows.

A driver patch has no Windows test counterpart: its page gets
`<!-- winum-test: l3-only: reason -->` with this reproducer.
`present-drag-vk.c layered` (owned layered windows over a Vulkan child)
must keep working.

## The task

1. A candidate patch in `patches/candidates/winewayland-client-subsurface-zorder/`
   (`series`, the patch, `README.md` as the other candidates have),
   against Wine 11.23 plus winum's current `patches/series`, on a branch
   `topic/winewayland-client-subsurface-zorder` from `main`. Own code,
   in the style of the surrounding winewayland code; the patch header as
   `AGENTS.md` describes. neutron-wine
   (github.com/Nico-LaFoucate/neutron-wine, LGPL) may be read as a guide
   for how others handled Wayland subsurfaces; nothing is copied, and the
   header credits it only if it showed the way.
2. What the fix should do: when a client subsurface is configured,
   restack all client subsurfaces of that top-level window in the Win32
   z-order of their windows - bottom first, each `place_above` the
   previous one, the lowest above the top-level surface - and then the
   owned popups' subsurfaces above the topmost client subsurface (so
   AutoCAD's command line strip and its orbit popup stay visible over
   the drawing). Child windows of child windows count in painter's order
   (a window, then its own children above it). Things to get right:
   - `build_hwnd_list()` / `NtUserBuildHwndList()` and
     `NtUserGetWindowRelative()` already exist in `window.c`;
   - `wayland_win_data_get()` takes `win_data_mutex`: check what is
     already held where the restack is called (`set_client_surface()`,
     `wayland_client_surface_attach()`, the present path from
     win32u's `client_surface_present()` under `surfaces_lock`, from
     vkd3d-proton's present thread) and do not call into win32u
     functions that may take other locks while holding it - or collect
     the hwnd list before taking it;
   - subsurface stacking is applied on the parent's next commit
     (`wl_surface_commit` of the top-level surface, as the code already
     does after reconfiguring);
   - only restack when the order can have changed, or keep it cheap:
     vkd3d-proton presents reach this path on every frame.
3. L0: the series with the candidate builds for both architectures with
   `--fuzz=0` (the trial build workflow used for the X11 candidate is on
   `topic/winex11-vulkan-offscreen-present` /
   `test-run/winum-11.23-2-vkwait-trial`; make the same kind of trial
   branch `test-run/winum-11.23-2-wayland-zorder-trial` with the
   candidate copied in, and give the maintainer the run number and the
   download and test commands).
4. L2: winewayland has no Wine test suite; run the paired comparison of
   the neighbouring suites (`win32u`, `user32` window tests) as the
   existing `test-*.yml` workflows do, and say plainly what L2 covers
   for a Wayland driver patch (the CI runs X11 or no display).
5. Write the patch page `docs/patches/winewayland-client-subsurface-zorder.md`
   (as the other pages: problem as the user saw it, cause down to the
   function, the fix in plain words, how it was found, validation table,
   notes for a Wine bug report, history) and update this directory's
   README.
6. Hand it to the maintainer for L3/L4 and to Codex for cross review
   (a short message for Codex: what to read, what to look for - locks,
   use after free of win_data or surfaces, stacking of popups, cost per
   present).

## Tests the maintainer runs (Arch, KDE Plasma 6 Wayland, RX 9060 XT)

Commands for the maintainer: variables on their own `export` lines;
ask for filtered output, never whole logs. The trial Wine goes to
`~/winum-trial/<name>/` and is put first in `PATH`; prefixes:
`/mnt/nvme/acad-wl` (AutoCAD 2027.1.1 on winewayland, DirectX 12 /
vkd3d-proton), Inventor on its own Wayland copy.

- `present-stack-vk manual`, `manual raise`, `manual nested`: as the
  Windows column of the table above (Space adds and removes B).
- `present-drag-vk child`, `child layered`, `top layered`: colours
  change while the left button is held.
- AutoCAD: orbit shows intermediate frames; zoom; command line (issue
  4: does it still disappear when the mouse is over it?); dynamic input
  box while drawing a circle (issue 5: flicker?); open a second drawing
  (issue 1 crash `wl_subsurface ... no parent` and issue 2 old drawing
  over the new one - may be related, record what happens).
- Inventor 2027 on its Wayland copy: orbit, ViewCube, DirectX 11 and 12
  (record the graphics driver with every L4, `AGENTS.md`).

## Do not

- touch `topic/winex11-vulkan-offscreen-present` (the X11 present
  candidate, design closed after three rounds);
- put the candidate into `patches/series` (that needs cross review and
  validation first) or make tags or releases;
- push branches with other names than `topic/<name>` and
  `test-run/<name>`;
- add trailers other than the one `Co-Authored-By:` line.
