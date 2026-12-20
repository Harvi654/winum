# Vulkan child clipping measurement

The handoff trial shows an inactive drawing destination extending 27 pixels
into the bottom strip. Test a rectangular ancestor independently of AutoCAD.
This is a hypothesis about the hierarchy. No Wine change is included.

Build with build-vk-clip-measure.yml. It reuses the repository's original
present-stack-vk renderer (Claude, LGPL-2.1-or-later) at the pinned revision
and checks its SHA-256. Run run-measure.bat on a Windows machine with Vulkan
for both architectures. Use an unobscured window at 100% and leave it alone.
Record visible colours as well as result files and exit codes. A missing ICD
is an unavailable reference. The renderer counts attempted presents.

Each phase lasts two seconds. First A is red. Then B is green with A offset
at (91,27). Creation alone does not force B to the front. Back puts A in front and offsets B. Shrink reduces only the parent
height, first without new frames and then with both presenting again.
Look for colour below or to the right of the parent in the black area.
Sample points in root client coordinates are (240,120), (48,height+12),
(240,height+12) and (490,120). A/B denote the two children and R the root.
Screen readback can be unavailable or misleading on native Wayland.

From the owned popup trial directory use
`bash "$POPUP_BASE" handoff vk-clip` for the KDE baseline on d13a6ba.
The same verified bundle (50626976648, cac6d44) is available with
`bash "$POPUP_BASE" bundle vk-clip` for transfer to Windows.

### Handoff baseline on KDE Plasma 6

Both architectures completed five samples with hits ARRR throughout and
no protocol matches. In particular the second phase still hit A. Only
the back phase explicitly raises A and lowers B. Do not infer the visible
colour from hits or from the unavailable ffffffff screen samples.

Run `python3 -B destinations.py /path/to/popup-test.directory` on saved logs.
It pairs a destination with the immediately preceding same-thread Wayland
client update and identifies A and B by swapchain creation order. Overhang
is measured against the known parent right and bottom edges. A prior
destination was recorded before this phase. Unpaired updates or a missing
commit can make it stale. This cannot establish what KDE actually displayed.

### Windows dual-boot reference, bundle 50626976648

On AMD Radeon RX 9060 XT both x86_64 and i686 exited 0 with both
swapchains at 480x240, two images, FIFO. All five samples on each build
returned ARRR and BGR 001a1acc at the centre, 00000000 at both lower
probes and the right probe. The second-phase screenshot shows the red
overlap in front of green, with black beyond the parent on both edges.
The original child A remaining on top in this phase matches Windows.

| Phase | Parent height | Attempted frames A/B | Lower sample y |
| --- | ---: | --- | ---: |
| first | 240 | 1/0 | 252 |
| second | 240 | 2/1 | 252 |
| back | 240 | 3/2 | 252 |
| shrink-quiet | 200 | 3/2 | 212 |
| shrink-draw | 200 | 4/3 | 212 |

At shrink-quiet the lower samples are inside the old parent but outside
the new one. They were already black by the two-second observation with
no further present. A fix triggered only by the next frame would miss
this case. This measurement does not establish exact repaint latency.
The KDE hit tests agree, but comparing pixels still requires visual
observation because the Wayland screen reads were unavailable.

Both KDE traces used a (4,30) client origin relative to the visible
window. The filter now calibrates from the first full-size A. In client
coordinates the offset child reached (571,267) in second and back.
After parent shrink, A still ended at (480,240) and B at (571,267)
both before and after fresh frames. That leaves 40 and 67 pixels below
the new edge and 91 to the right for B. These are paired driver requests.
Use Windows as the pixel reference and check KDE visually.

### Candidate v1

The [paired workflow](https://github.com/Harvi654/winum/actions/runs/50632456684)
builds vk-clip-debug at 272cbe3. Use the existing remote-clip working
directory and the scripts on topic/winewayland-vulkan-child-clipping.
The package check requires the handoff stack plus both incremental patches.

Run `bash "$POPUP_BASE" vkclip vk-clip` in Plasma Wayland. Look for red
and green staying inside the parent. Margins should remain black even in
the first two seconds after shrink. The script prints calibrated geometry.
If no protocol or visual regression, run `bash "$POPUP_TEST" vkclip panel`.
Use blank drawings and tap left Shift after each settled state (Start,
first, second, first, Start, second, first). Keep the window maximized.
Report the bottom strip for each drawing and send only summaries.

### v2 trial

Use `bash "$POPUP_TEST" vkclip2 bounds` after the package job of
[50648078995](https://github.com/Harvi654/winum/actions/runs/50648078995)
succeeds. Only this package contains both the notification change and
the diagnostic. Keep the root maximized. Mark Start, blank A, blank B,
A and B using left Shift. Check the strip each time. If the panel recovers
repeat `bash "$POPUP_BASE" vkclip2 vk-clip` for the shrink control.

The v2 limit covers attempted presentations. A 2x2 minimum can also
combine independent small widths and heights. saw_2x2=1 means an actual
2x2 image extent was seen in a traced viewport decision for this HWND.
A zero does not exclude attempts that never reached that trace. Neither
field proves that a particular buffer reached the screen.

### v3 trial

After [the package job](https://github.com/Harvi654/winum/actions/runs/50663240292)
succeeds run `bash "$POPUP_TEST" vkclip3 bounds`. Use Start, blank A,
blank B, A, B and mark each settled state with left Shift. Keep the
window maximized. Watch the bottom panel and look for any stretching or
stale content on return. The filter infers covered from a changed
destination with the source unset. For the previous example the desired
destination ends at 1007 instead of 1034 even if limit stays at 2x2.
The summary reports requested geometry, not visible pixels.

The [v3 tab test](../../patches/winewayland-vulkan-child-clipping.md#v3-validation-2026-12-20)
passed on the maintainer's desktop. Repeat the margin control with
`bash "$POPUP_BASE" vkclip3 vk-clip`. Use `bash "$POPUP_TEST" vkclip3 resize`
for a separate check with a single blank drawing, unchanged desktop scale
and no tab changes. Tap left Shift after each settled state. Start maximized,
restore, resize by dragging, maximize, tile left and maximize again.
Report the first bad mark and any white edges, offset or missing panel.
Only share the printed summaries. The resize mode omits the large Vulkan
creation trace, so api=? is expected for local clients. Compare root
window, client, visible and configure geometry against the Vulkan bounds.

### Separate root resize failure on v3

The single-drawing trial reproduced the missing bottom after tiling left
and maximizing again. Edge dragging was unavailable. The maintainer
reported recovery only after restarting AutoCAD. At mark 5 the tiled
window and client both measured 960x1040 and the drawing ended at 1007.
At marks 2, 6 and 7 the window was (-4,-4)-(1916,1036) and the client
(0,0)-(1920,1078). The Vulkan input, ancestor bottom and destination all
ended at 1049 relative to a 1040-high surface. The 38 extra client rows
were already present before Vulkan clipping. The origin alone does not
explain the failure since mark 5 also had origin (-4,-4).

Run `python3 -B "$POPUP_DIR/resize.py" "$CLIP_WORK/acad.J3uiQJ"` locally.
The filter uses the largest traced toplevel in the marking process.
It shows the last six distinct frame transitions per interval, or the
last known state if unchanged. Insets are left, top, right, bottom.
Negative values mean the client extends outside the window. Compare
WS_MAXIMIZE, WS_THICKFRAME and WINE_SWP_RESIZABLE. A missing SC_SIZE
does not establish which hit test the application returned. Share only
the numeric summary.
