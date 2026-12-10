# Diagnostic test plan

## A. Existing GDI control

Build using `build-measure-bundle.yml` with
`list=docs/wine-repro/winewayland-webview2/measure.list`. The resulting
`measure-bundle` artifact contains `child-paint-x86_64.exe` and
`child-paint-i686.exe`. Check the artifact's `SHA256SUMS`. Use the same
x86_64 PE for all Linux runs, including XWayland. Run each executable
without arguments. The first process automatically starts the second
process with its parent HWND. The generated batch runner is intended for
unattended measures, so launch the executables individually.

On Windows, copy the verified bundle into the maintainer's offline VM.
From Command Prompt, run `child-paint-x86_64.exe > paint-x86_64.txt 2>&1`
and repeat with the i686 names. In each run, observe the right panel before
moving the pointer, move into that panel without clicking, then observe
again and close the window. Send text counts only. There is no WebView2
dependency.

| Run | Build and environment | Record |
| --- | --- | --- |
| Windows reference | Offline Windows VM, x86_64 and i686 | Both paint counts, visible colors, change on pointer input, exit status, Windows build and DPI |
| X11/XWayland reference | Baseline trial, matching X11 driver | Same fields, screenshot counts after input |
| Native Wayland baseline | Baseline trial on KDE Plasma 6 | Same fields |
| Native Wayland candidate | v3 trial on same compositor/output | Same fields, plus any protocol disconnect |
| Optional second compositor | Weston, same pair if compositor behavior differs | Separate visible results and protocol replay |

Use distinct disposable prefixes. Set `HKCU\Software\Wine\Drivers` value
`Graphics` to `x11` or `wayland` and stop the corresponding server before
launch. Verify the successfully loaded `GraphicsDriver` value under
`HKLM\System\CurrentControlSet\Control\Video` while the test window is visible.
Keep output scale, window geometry, artifact hashes and input sequence fixed.
Save an unmodified screenshot before and after pointer input in the right
panel. Run `python3 check-screenshot.py CAPTURE.png` on each capture and keep
both color counts, even when the default checker fails. The historical
counts describe one scale and geometry. Use the matched controls for current
comparison.

**Success:** a valid set of paired measurements with both processes painting
and the green panel visible. **Failure:** invalid control (missing green/paint,
wrong backend, compositor failure) or a reproducible mismatch in foreign
blue visibility. **Stop:** classify the mismatch before adding a new test.
A valid matched Linux comparison is actionable while the Windows run is pending.

### Stage A measurements, 2026-12-09

Maintainer measurements with the CI-built PE. KDE Plasma 6 used the
`07e6450` baseline, a fresh prefix per driver and matched monitor, scale and
window size. All runs logged one green and one blue WM_PAINT.

| Environment | Initial observation | Pre-hover capture (green / blue) | Post-hover capture (green / blue) |
| --- | --- | --- | --- |
| Windows 10 offline VM, x86_64 and i686 | Both visible immediately, hover made no change | Visual only | Visual only |
| KDE native Wayland (`winewayland.drv`), x86_64 | Only green visible, including after hover or clicking elsewhere | 48018 / 0 | 48018 / 0 |
| KDE native Wayland, v3 (`winewayland.drv`), x86_64 | Only green visible | 48018 / 0 | 48018 / 0 |
| KDE XWayland (`winex11.drv`), x86_64 | Blue appeared after the first click, including a click in the terminal | 48018 / 48028, after that click | 48018 / 48028 |

The XWayland startup state is a visual observation. Both XWayland captures
followed the first click, and the click's effect on Wine internals has
not been isolated. The native Wayland capture confirms absent visible
pixels despite WM_PAINT. DC binding and owner backing contents are still
unmeasured.

Strip trailing CR before matching the Wine text log:

```bash
awk '{sub(/\r$/, "")} /^paint pid=/ && /kind=1$/ {green++} /^paint pid=/ && /kind=2$/ {blue++} END {printf "WM_PAINT green=%d blue=%d\n", green, blue}' "$GDI_WORK/$GDI_RUN.paint.txt"
```

The maintainer ran the [v3 build](https://github.com/Harvi654/winum/actions/runs/48250110677)
with the same executable and a fresh prefix. On both native Wayland builds
the cursor disappears within the expected blue panel bounds and reappears
on exit. This is consistent with the child participating in hit testing at
the expected geometry. It does not record delivery of pointer messages,
the selected cursor handle, or pixels in a backing buffer.

## B. Locate the GPU child presentation boundary

The AutoCAD v3 trace found no dcomp.dll load or fixme:dcomp. Treat
DirectComposition as out of scope for this session. Loaded D3D11, DXGI,
OpenGL and Vulkan DLLs alone do not identify which process presents to
which HWND. Wayland surfaces used in a subsurface relationship must be
on the same connection. The hypothesis is that Wine cannot attach the
foreign GPU child's output to a usable parent in its connection. GDI and
GPU may encounter that ownership boundary through different mechanisms.
[AutoCAD measurement](https://github.com/Harvi654/winum/blob/4f4624d6bcadeb086d02725e86e22c92ea793f6c/docs/wine-repro/winewayland-cad/README.md#start-page-and-cursor-two-cheap-measurements-2026-12-10)

### B1. GPU child ownership control

The existing `nested` and `foreign` modes use B as a child of A. In
`foreign`, a second process owns B and its Vulkan swapchain. The CAD
record identifies the measured executable as SHA-256
`088663ee...270881803` (run 48439517925).

| Environment | Result |
| --- | --- |
| Windows 10 dual boot, same EXE | `auto foreign`: B visible, green (26,178,26). `auto nested`: B visible, blue. |
| KDE XWayland, v3 trial | Foreign B visible, 59 reported presents. |
| KDE native Wayland, baseline `07e6450` | Red only, 44 reported B presents. |
| KDE native Wayland, v3 | Red only, 52 reported B presents. |

The helper timed out at teardown on all systems, including Windows
(exit 99). Use the pre-teardown visual result. Present counts alone do
not establish API success, surface attachment or display.
[Linux result](https://github.com/Harvi654/winum/commit/58b2040939aad5b03a3a17a1dadf9dcc5a1bc54a) ·
[Windows and teardown record](https://github.com/Harvi654/winum/blob/dc5081cdfa3ff689ad925f2f6cb3a1c980e1d9f3/docs/wine-repro/winewayland-cad/README.md#start-page-and-cursor-two-cheap-measurements-2026-12-10)

**Attachment result:** baseline `07e6450`, `WINEDEBUG=+pid,trace+waylanddrv`,
one `auto nested` versus `auto foreign` comparison:

| Mode and process | Client surface updates | Client reconfigures |
| --- | ---: | ---: |
| Nested, one process | 36 | 38 |
| Foreign, parent A | 8 | 9 |
| Foreign, helper B | 22 | 0 |

B has no local top-level surface for A. The trace and the driver's
detach path identify the missing subsurface attachment. B's frames
go to a roleless `wl_surface`. [CAD attachment trace](https://github.com/Harvi654/winum/blob/e87f622/docs/wine-repro/winewayland-cad/README.md#start-page-and-cursor-two-cheap-measurements-2026-12-10)

**Next GPU measurement:** establish one producer image handoff,
one import/attach in a subsurface on A's connection, one visible color,
and one release before reuse. Check chosen format, modifier and sync
support first. Keep the existing Vulkan test as the end-to-end control.
Defer the GDI probe.

### B2. Deferred GDI diagnostics

Node Q tracks a separate future candidate for Inventor Home. Begin once
the Vulkan experiment shows B in both manual and auto foreign mode on
native Wayland with the Windows reference. Record the visible color
before helper teardown. A successful build or an accepted Vulkan frame
alone leaves this gate open.

The Inventor renderer issued 153 GDI blits to HWND 4018e with 153 DC
updates lacking a backing surface. First reproduce the missing blue
pixels with child-paint, then examine one paint at the DC binding and
owner backing buffer as described below. Keep the same-process green
panel as the control. Validate the eventual GDI candidate separately
on child-paint and Inventor Home. [Application trace](RESEARCH.md#application-presentation-trace-2026-12-10)

| Result | Next check |
| --- | --- |
| No paint or no content is produced | Check child creation, expected PID, parent/owner, nonempty visible/update region and first invalidation. In WebView2, check controller/navigation HRESULT, process-failure event and local HTML message before tracing native paths. |
| Both paint, blue missing on both native builds | Capture DC surface binding and owner buffer at one paint. If the child draws without a destination and no blue reaches the owner, investigate DCE surface transfer. |
| Blue reaches the owner buffer but remains hidden | Remove or raise only the overlapping sibling in the synthetic scene. If blue appears, use existing `present-stack-vk`, `wl-stack.py` and candidate notes to distinguish stack/role behavior. If blue stays absent, inspect one buffer attach, damage, commit and visible capture. |
| Blue appears with wrong bounds | Use one partial invalidation and one outside sample. Vary clipping styles one at a time and compare the server/DC clip to owner damage. |
| Blue appears then goes stale | Alternate two colors with a second explicit invalidation. Distinguish stale producer pixels, skipped dirty update, and stale attachment. Repeat after resize/reparent only if identity changes correlate. Use `present-churn-vk` for a suspected role or parent lifetime fault. |
| Blue appears only on v3 | Reproduce twice and check owner pixels before capture in each build. Compare stacking/lifetime with the same paint path before proposing a transfer patch. |
| Blue is visible on both native builds | Record historical GDI result as resolved for this reproducer/configuration. Move to C for the page symptom. |

**Success:** locate the first stage where the expected update is missing.
**Failure:** if probe changes behavior or compositor fails, mark that run
incomplete. **Stop:** once one boundary discriminates the result, stop
collecting broad traces and document the smallest follow-up.

### Deferred probe on the baseline

Trace a single green and blue paint in the same synthetic run. At
`win32u/dce.c:update_visible_region`, record the child and top HWNDs,
whether the top HWND lookup is `WND_OTHER_PROCESS`, whether the visible
region is nonempty, and whether a surface is passed to `set_visible_region`.
At the owner's `winewayland.drv/window.c:set_window_surface_contents`, sample
panel interiors from the outgoing SHM buffer in surface coordinates and
record when that sample occurs relative to the foreign paint. Use the
observed green update as the positive control. Report only panel colors and
the bounded trace fields.

A missing foreign DC destination with a valid clip and no blue update at the
owner supports the surface transfer hypothesis. Blue pixels in the outgoing
owner buffer direct the next check to damage, commit and occlusion. If the
owner never flushes after the foreign paint, record that separately from a
flush containing no blue. The cursor symptom can be investigated independently
with hit-test and cursor messages if it still matters after localization.

## C. Standalone WebView2, if the GPU control leaves the application path open

Use an original host and local HTML page. Start with a windowed controller.
Use a button, input field and repeating visible color marker with paired
`postMessage` counters. Log controller creation/navigation HRESULT, process
failure, counter, bounds, focus and timestamps. Compare wall-clock visible
captures with messages to distinguish script activity from frame production.
Run matched OS/runtime/host options, first using the software configuration
and then the default mode only if it can discriminate a failure. Record
effective runtime options and independent rendering evidence. A flag by itself
does not establish the active frame path. Try a composition or window-to-visual
host only if a relevant public hosting call or app behavior points there.

VM runtime provisioning is a maintainer decision. Before a host is built,
choose the public Microsoft.Web.WebView2 NuGet SDK version, verify its package
license and record its SHA-256. Fetch headers/loader in CI only, without
committing SDK or runtime binaries. SDK version, package digest and license
approval are pending selection for this gated test. [NuGet package](https://www.nuget.org/packages/Microsoft.Web.WebView2)

**Success:** repeated visible color changes and matching input in windowed
mode. **Failure:** classify creation/navigation failure, script active with
absent/stale visual frames, software success with GPU failure, or rendering
success with broken focus/layout. **Stop:** compare the first divergent
boundary. For GPU-only failure, test one public resource/control handoff. For
correct rendering with bad input/layout, log focus and bounds on one resize.

## D. Maintainer CAD integration

With separate private disposable prefixes and matching runtime, graphics
backend and DPI, measure Inventor Home and AutoCAD Start, Open/New, switching
views, resize/maximize/restore, keyboard and mouse, and normal shutdown.
Record Inventor DX11/DX12 and AutoCAD D3D/DXVK/vkd3d-proton configuration and
compare within a configuration. **Success:** both pages render and refresh,
input and layout work, transitions and shutdown complete normally. **Failure:**
record first divergent operation and isolate the corresponding synthetic
control. **Stop:** after targeted paired smoke tests or the first invalid
environment. Return filtered summaries and synthetic pixel counts.

A future change needs L0 and relevant paired L2, L3 using real visible output
alongside protocol evidence, and later L4/L5 as applicable. Driver-specific
changes can use a documented l3-only reason. Common public API changes need
L1 and proportionate differential coverage. Use DBCT for a measured high-risk
contract, especially clipping or reentrancy, if the proposed fix changes it.

## E. Foreign cursor L1

The AutoCAD v3 trace recorded 80 foreign icon-handle warnings and 38
Wayland cursor buffer lookup errors during about five seconds of pointer
movement. This is the same failure signature documented for Premiere.
Test OS-level cursor lookup independently from the Wayland visible
cursor symptom. [Neutron precedent](https://github.com/Nico-LaFoucate/neutron-wine/commit/becf6b0)

1. In the offline Windows 10 VM, process A creates a **private** cursor
   with `CreateCursor`, a distinctive mask and a known hotspot. Pass the
   numeric `HCURSOR` to same-bitness B over a controlled IPC channel.
   Keep the source cursor live until B acknowledges the lookup.
2. A calls `GetIconInfo` on its own cursor. B calls it on the foreign
   live handle and on its own private cursor for a control. Record the
   BOOL result, last error on failure, icon/cursor flag, hotspot and
   dimensions plus a stable mask comparison on success. Delete returned
   bitmap copies. A destroys its source cursor only after B is done.
   Run x86_64 and i686 separately. Use the measured Windows values as
   L1 expectations, then compare the same program on Wine. Mixed
   bitness, stale handles and lifetime races can follow if a design
   changes ownership or cleanup.
3. If Windows lookup succeeds and Wine rejects the foreign handle,
   investigate making resolved cursor image data available through the
   existing cross-process USER handle path, with stable lifetime and
   owned bitmap copies for the caller. Keep the API test with the common
   change. Depending on the measured contract and cost, a separate
   Wayland fallback could retain the last valid image when a non-null
   handle cannot be resolved. Preserve explicit NULL and intentional
   transparent cursors. Validate this fallback on a separate L3 pointer
   enter/leave test with an actual Wayland cursor, independently of L1.

**Stop:** once Windows reference behavior and Wine's first divergence are
recorded. The public API result determines the scope of any common fix.

### Windows and Wine reference, 2026-12-10

The maintainer ran both executables from build 48439177952. Each run
completed with exit 0. Wine used winum-11.23-2 baseline `07e6450` in a
disposable prefix configured for native Wayland.

| System | A-local | B-foreign | B-local |
| --- | --- | --- | --- |
| Windows 10 offline VM, x86_64 and i686 | Success | Success | Success |
| Wine baseline, x86_64 and i686 | Success | Failure, 1402 (`ERROR_INVALID_CURSOR_HANDLE`) | Success |

Every successful lookup returned `icon=0 hotspot=7,13 color=0`, a
32-by-64 mask, AND checksum `2156d97e` and XOR checksum `2cd3e08f`.
This establishes a common API deviation for a live private monochrome
cursor passed to a second process of the same bitness. Wine's
`NtUserGetIconInfo` returns 1402 when `get_icon_ptr` fails. These measured
Windows results supply the L1 expectations for that case. The API probe
does not set a displayed cursor. The Wayland symptom has separate
evidence in the AutoCAD trace.
