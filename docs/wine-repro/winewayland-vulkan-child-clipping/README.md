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
