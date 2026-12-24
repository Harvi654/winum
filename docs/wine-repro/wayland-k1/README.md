# K1 partial overlap measurement

See [K1-N4 remote GL progress](n4.md) for the automated host pause,
positioning and termination probes.

## K1-N3 quiet move and frame change

The [N3 bundle](https://github.com/Harvi654/winum/actions/runs/51661428968)
uses the same desktop precautions as the automatic runs below. Use KDE
Wayland at 100% scale with Spectacle, Python Pillow and authenticated gh.
After the [paired Wine build](https://github.com/Harvi654/winum/actions/runs/51661323775)
succeeds, run from this directory on a clear test desktop.

```sh
bash run-n3.sh "$CLIP_WORK"
```

Leave K1 focused and unobscured, with the pointer outside the test area.
Allow about four minutes plus downloads. The launcher checks the workflow,
revision and artifact digests, then runs A09 and A09 + A19 in separate
fresh prefixes. Both use the same release base, A01, B01, RGB10 and a
diagnostic trace of A09 hold creation and timer detach. Each runs local
and remote scenes on both architectures. Share the combined summary only.
For an independent Windows reference use
`bash run.sh "$CLIP_WORK" --download-only --n3` and extract into a fresh folder.

The child owner moves the green child from x=40 to x=80 at fixed size
240 by 160, or applies SWP_FRAMECHANGED without moving in a fresh scene.
The helper pumps messages between steps. Quiet and late samples start
about 1.2 and 4.2 seconds after the change, with no producer swap until
the final blue control. The timer interval is 500 ms. Check actual
timer_detach order in the remote trace before attributing a blank to it.
Trace markers precede the capture request. A detach during capture
cannot be ordered against the compositor snapshot from these logs alone.

KDE codes use five horizontal regions with boundaries 40, 80, 160, 280,
320 and 360. They cover the old edge, producer core, common overlap,
new edge and red control. A retained frame would give GGGRR initially
and KGGGR after moving. KKRRR would expose the black background and
red sibling. Compare local and remote before interpreting any difference.
Windows still prints three colors (core, overlap, control) plus separate
old/new edge codes. A complete trace requires the two producer queues,
balanced releases, ordered markers and the expected presenter startup
trace. Startup alone cannot prove which thread handled every message.
No color agreement or trace count alone establishes correctness.

### K1-N3 results

The paired KDE run (Wine trial 2924099, probe c01fc58) completed all
eight invocations and 64 samples. Both x86_64 and i686 gave the same
codes. Both variants include A01, B01 and RGB10. Each row gives the
first and second quiet samples together because they were identical.

| Change | Local on both builds | Remote A09 | Remote A09 + A19 | After blue, all paths |
| --- | --- | --- | --- | --- |
| Move 40 px right | KGGGR | KKRRR | KGGGR | KBBBR |
| Frame change in place | GGGRR | KKRRR | GGGRR | BBBRR |

All scenes began with GGGRR. Without A19 all four remote traces show
change, hold, timer detach, then the first quiet marker. The missing
green area exposed the black background and red sibling until the next
swap. With A19 all four traces show presenter startup and no hold or
timer detach during the quiet interval. The old edge cleared on move
and the new edge filled. Every remote trace had two queues, two releases,
no intervening queue and no counted protocol or GL errors.

Without A19 the trace counted two external chain creations per invocation.
With A19 it counted one despite two host create entries. The entry trace
precedes forwarding to the presenter, which enters the same function.
Use external creation counts for this comparison.

Keep A19 for integration review. The evidence supports preservation at
constant size with a responsive host. It cannot isolate the size check
from the threading change or establish whether A09 is needed during a
real resize. No native Windows N3 measurement is included here.

## Automatic color observations

For new runs use the [combined bundle](https://github.com/Harvi654/winum/actions/runs/51438455001)
at a7b62ff. It runs overlap, quiet hide and hidden repaint, each local
and remote on both architectures. Allow about three minutes per variant.
Keep K1 focused and unobscured at 100% scale. Move the pointer away and
leave the test desktop alone. No manual color list is needed.

```sh
bash run.sh "$CLIP_WORK" --download-only --auto
K1_CACHE="$B01_TRIAL" bash run.sh "$CLIP_WORK" --b01 --auto
K1_CACHE="$A01_B01_TRIAL" bash run.sh "$CLIP_WORK" --a01-b01 --auto
```

On Windows extract k1-auto.zip into a fresh folder and run run-measure.bat.
Return summary.txt for each OS. The sample lines include the foreground flag,
geometry and desktop GetPixel colors in left, overlap, right order. A question
mark, foreground=0, failed exit or missing phase needs investigation.
Keep the generic flag with the results when comparing hardware and VM runs.

On KDE Wayland install spectacle and python-pillow. The opt-in --auto
launcher samples the active window on each flushed phase marker. It
creates a fresh private directory in /dev/shm per PNG and removes it
after reading. Do not switch to a private window. Spectacle settings
may affect clipboard or history. Use a clean test desktop. No image
is uploaded or included in the report. Return summary.txt, or colors.txt
for a short visual report. Linux visual lines come from Spectacle,
not Wine desktop reads. Each mode records every phase, including repeats.

A sampled observation is not a pass. The observer checks foreground,
window or client size, black margins and the interiors of the three
regions with a 32-level per-channel tolerance. It checks the exposed
controls and phase order without requiring a particular overlap color.
It cannot prove GPU frame identity or guarantee the compositor presented
a new frame. Results outside the time budget, mixed regions, missing
markers and unavailable capture are incomplete. If capture fails, retain
the text report for diagnosis. Earlier manual instructions below describe
the individual historical probes.


[Experiment and interpretation](../../compatibility/remote-order.md) ·
[Build 51343679026](https://github.com/Harvi654/winum/actions/runs/51343679026)

The same executable draws two overlapping GL children, first in a
single process and then with a helper owning the green/blue child.
Keep the window visible at 100% scale. Move the pointer away and do
not interact. Each scene takes about fifteen seconds.

## Native observations and follow-up

[First build](https://github.com/Harvi654/winum/actions/runs/51331197405)
at f98f1fd, Windows 10 and 11, x86_64 and i686, local and remote.
All eight sequences completed and agreed. The visual report agreed
with desktop GetPixel. This records the tested configurations only.

| Phase | Top HWND | Left strip | Overlap | Right control |
| --- | --- | --- | --- | --- |
| green | producer | green | green | red |
| raised | red | green | green | red |
| blue | red | blue | green | red |

Our prediction of red in the overlap after raising the sibling was
wrong here. The test originally drew red only before creating the
producer. It did not issue another red swap on exposure. A retained
green pixel does not by itself identify a stale Wayland surface.

On Winum 11.23-2 both local sequences completed with unavailable
desktop reads. The observer saw red in the overlap after raising.
Both remote sequences exited incomplete before the first sample.
No external swapchain creation was logged. The failing API is unknown.
The previous wl_subsurface@ counter missed other protocol ID formats.

## Explicit repaint results

[Second build](https://github.com/Harvi654/winum/actions/runs/51334294385)
at f7d2009. Windows 10 and 11 agreed across x86_64 and i686, local
and remote. The first three phases matched the first build. All eight
scenes reported format 4 with PFD_GENERIC_FORMAT set. See the later
[Windows 10 dual-boot reference](#windows-10-dual-boot-reference).

| Phase | Left strip | Overlap | Right control |
| --- | --- | --- | --- |
| repaint upper red | blue | red | red |
| cyan swap below | cyan | red | red |

On Winum 11.23-2, both local runs reported format 245 without
PFD_GENERIC_FORMAT. The observer saw red at overlap from the raise
onward, matching the last two native frames. Desktop reads were
unavailable. On both architectures the remote helper made its GL
context current but exited with code 21 before calling SwapBuffers.
The first glGetError was after both glClearColor and glClear. The
reported Win32 last error 5 cannot identify a GL failure. Neither
trial logged a remote creation attempt. The 15 placement calls per
run cover all windows and cannot establish remote stacking.

## Diagnostic follow-up

The third build keeps the scene and reports GL errors after context
activation, before setting color, after each clear operation and after
swap. A pending error is recorded and drained to isolate later calls.
Any recorded GL error invalidates the run even if subsequent draws
succeed. A failed clear stops before swap and triggers a viewport and
optional GL framebuffer query. The query reflects the application view.
It may differ from Wine's internal framebuffer. Helper exit 40 indicates
a completed sequence with GL errors. Linux enables Mesa diagnostics and
Wine WGL errors. Trace counts are process-wide aggregates across the run.

The helper now uses a 32-bit handle field
across processes and reports setup errors. Helper exit 10 means an
invalid parent, 11 child setup, 12 GL setup, 21–23 draw or swap and
31–33 ready notification. 259 at cleanup can mean still running.
Last error is advisory because some APIs leave it unchanged.

Output lists **overlap first**,
then strip and control. Desktop GetPixel reports BGR values. Red is
000000ff, green 0000ff00 and blue 00ff0000 and cyan 00ffff00. ffffffff means unavailable.
A completed sequence only records progress and checks on geometry and
window order. An inaccessible or misleading desktop readback requires
independent compositor observations. Color reads alone cannot establish
the number of client surfaces or prove a missing placement.

## Framebuffer failure and controls

[Third build](https://github.com/Harvi654/winum/actions/runs/51342503520)
on Winum 11.23-2, x86_64 and i686. Both local sequences completed with
zero reported GL errors. Both helpers selected format 245 and failed
their first glClear with GL_INVALID_FRAMEBUFFER_OPERATION (0x0506).
The application reported a 240 × 160 viewport and
GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT (0x8cd6). Each trace had two
240 × 160 color buffer creation lines, one framebuffer error and no
remote creation attempts. No swap or remote ordering conclusion follows.
The earlier zero error count used a trace without err+wgl.

[Wine 11.23](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L787-L895)
chooses storage from channel widths and sRGB capability. The trace
dimensions are requested sizes, not proof of usable storage. Run
`python3 -B trace.py /path/to/third-trial` to count the logged channel
widths, slots and internal status codes without exposing raw traces.

Build 3881452 preserves the original request. The Linux launcher also
runs an independent remote scene requesting eight alpha bits in the
helper only. Check actual rgba, depth and stencil. The driver may
select the same format or change several properties. The second run
skips the local scene, so compare the helper's initialization before
drawing conclusions about timing. The Windows batch keeps the original
request. The existing native reference suffices for this Linux diagnostic.

After a failed clear only, the helper tries four new texture-only
framebuffers in its current context. It checks each after attaching
one and then two 240 × 160 color textures with level zero as the maximum.
0x8cd5 means complete. Compare RGB8 with RGBA8 and SRGB8 with
SRGB8_ALPHA8. These probes exclude depth, stencil and Wine's internal
context. A difference is a lead, not proof of the failing attachment.
No failed clear is submitted. The script runs both requests even when
the first measurement fails. The combined exit remains nonzero if
either fails. Raw traces live in original/ and alpha8/ respectively.

## RGB10 trial

On the tested Wayland system both requests in 3881452 selected format
245 (10/10/10/0, depth 32, stencil 0) on both architectures. Both failed
before swap with 0x0506 and 0x8cd6. All four 8-bit texture controls
completed with one and two attachments. They do not test RGB10.

[Wine 11.23 color selection](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/opengl.c#L713-L753)
returns zero for this layout. The [trial](https://github.com/Harvi654/winum/actions/runs/51345097442)
adds only the [RGB10 mapping](../../../patches/candidates/win32u-rgb10-framebuffer/)
on top of the release series. Run the same measurement with a fresh prefix.

```sh
bash docs/wine-repro/wayland-k1/run.sh "$CLIP_WORK" --rgb10
```

The trial ignores cached release archives and checks the Actions ZIP digest,
package checksum and embedded build identifiers. Compare actual channel
widths first. Look for zero framebuffer errors, successful remote creation,
queued frames and a complete remote sequence. The unsupported_color counter
requires fixme+wgl, enabled here for new runs. Record visible left, overlap
and right colors for each phase separately. A completed sequence alone
does not establish correct stacking or color precision.

### Observed result and request timeline

On the same system with 2f0c58e, original and alpha8 on x86_64 and
i686 still selected 10/10/10/0 with depth 32 and stencil 0. All four
helpers reported zero GL errors and exited with ready=3. Each trace
recorded one external swapchain creation, three queue calls and three
release calls. Neither local control reported GL errors. No framebuffer
or protocol errors were counted. Alpha8 did not exercise an alpha channel.
The desktop reads were unavailable throughout.

Run `python3 -B order.py /path/to/k1.TRIAL` on that existing directory.
It reads only the two remote-only alpha8 logs. Use viewport destinations
200 × 160 for red and 240 × 160 for the producer at scale 1. Follow each
viewport to its surface and subsurface, then check placement requests
and the following parent commit. Distinguish the quiet raise from the
later red repaint. Offsets are relative to the first recognized Wayland
timestamp in each file. A dash means no timestamp was parsed.

These are selected client requests in log order. IDs can repeat after
destruction or across connections. Interleaving, missing requests or
ambiguous IDs prevent attribution. Queue and release labels record call
entry. Neither commits nor calls establish what the compositor displayed.

## Windows 10 and 11

Extract a fresh copy of the verified measure.zip on each machine and
run run-measure.bat. Allow both architectures to finish. Return only
result-k1-x86_64.txt, result-k1-i686.txt and exitcodes.txt per OS along
with any observations. No Wine configuration is needed on Windows.

## Wayland with Winum 11.23-2

From this checkout use a writable directory with space for a runtime,
prefix and local traces. The launcher needs authenticated gh with
Actions read access, Python 3, GNU coreutils and tar with xz support.

```sh
bash docs/wine-repro/wayland-k1/run.sh "$CLIP_WORK"
```

Append --download-only for just the Windows bundle. The launcher pins
the artifact from 3881452 and the published runtime by digest. Actions
artifacts expire after 30 days. A rebuild requires updating both
artifact ID and digest. An existing winum-11.23-2-x86_64.tar.xz under
the work directory is verified before reuse.

The script always creates a fresh trial directory, forces Wayland,
normally sets EmulateModeset only for order-helper.exe and confines wineserver
cleanup to the trial prefix. Share summary.txt and visible colors.
Keep raw traces local. Counts include both scenes and are routing hints
only. Correlate object lifetimes, actual host presents, placements and
parent commits before diagnosing K1. The launcher does not automate
compositor capture or infer a pass. N4 requires a separate experiment.

For the original trial run `python3 -B trace.py /path/to/k1.TRIAL`
from this directory. The script counts fixed markers in both logs.
Counts apply to the entire run. A call marker records entry only.
Zero means no matching trace line. Warnings were disabled in v1.

## Paired order comparison

The RGB10 remote-only logs on both architectures showed the 200 × 160
red child placed directly above the parent after the first release call
and before the second queue call, followed by a parent commit. There
was no placement of the 240 × 160 producer in the extracted requests.
The red buffer was attached again between the second and third producer
updates. This is consistent with the producer staying on top even after
red repainted. No usable timestamps or compositor pixels were available.
Repeated parent IDs in the combined logs prevent unique attribution.

[Run 51386864975](https://github.com/Harvi654/winum/actions/runs/51386864975)
keeps the release series, RGB10, B01, helper emulation and K1 executable
constant. A01 is inserted immediately after the released z-order patch
in the second variant. B01 is the byte-identical copy of the PR 14
routing patch from the AutoCAD branch. This pair does not test B01's
default routing with emulation disabled. The launcher checks the pinned
revision, the recorded Actions artifact digest, package
checksum and embedded patch identifiers.

```sh
gh run watch 51386864975 -R Harvi654/winum --exit-status
bash docs/wine-repro/wayland-k1/run.sh "$CLIP_WORK" --b01
bash docs/wine-repro/wayland-k1/run.sh "$CLIP_WORK" --a01-b01
```

Record left, overlap and right for each remote scene, especially after
the second red draw and the final cyan draw. Compare the same mode and
architecture. The compact trace omits commits. For parent commits use
order.py on the trial directory. A01 can nest content inside a wrapper,
so match the placement of the wrapper relative to red, not just the
buffer-bearing surface. A01 changes lifetime handling too. A visual
difference alone cannot isolate which part of A01 caused it.

### Paired results on the tested Wayland system

Both variants completed all four invocations. Each had two local and
four remote scenes. Each remote helper used 10/10/10/0 with depth 32,
stencil 0 and reported ready=3. Each invocation logged one external
swapchain creation, three queue and three release calls with no counted
framebuffer or protocol errors. The two requests selected the same format.

| Variant | Local, both architectures | Remote, both requests and architectures |
| --- | --- | --- |
| B01 + RGB10 | GGR → GRR → BRR → CRR | GGR → BBR → CCR |
| A01 + B01 + RGB10 | GGR → GRR → BRR → CRR | GGR → GRR → BRR → CRR |

These are manual observations of visible changes, left to right. Repeated
identical phases are omitted. The final cyan update exposes the difference
after red has redrawn. In B01 the producer covers the overlap. Adding A01
keeps red visible there while cyan appears on the exposed left. This
matches the native final state. The earlier GRR transition differs from
the generic Windows quiet raise, which retained GGR and then showed BGR.
The [automatic observations](#automatic-k1-observations) below include repeated phases.

In both remote-only B01 summaries, after the first release and before the
second queue call, red was placed above the parent. There was no matching
foreign placement. With A01 the foreign wrapper was placed above the parent
and red above the wrapper, twice. The compact summaries omit parent commits.
To inspect that interval without repeating the experiment, run from here:

```sh
python3 -B restack.py "$B01_TRIAL" "$A01_B01_TRIAL"
```

Supply the two trial directories in that order. The script counts the B01
routing trace across each alpha8 log and lists creations before the first
release. It prints placements and subsequent matching parent commits up
to the second queue call. Check for actual placements before interpreting
pending_parents=0. Numeric IDs can collide across connections. This is a
log-order check only. Both runs still enabled helper modeset emulation.

### Parent commit check

In both remote-only logs per variant the B01 branch logged once and
there were three queue and three release calls. Between the first release
and second queue, B01 placed red directly above the parent, followed by
one matching parent commit. A01 + B01 placed the wrapper above the parent
and red above the wrapper, followed by a matching parent commit. That
sequence appeared twice. No observed placement was left pending in this
interval. These are client requests, without compositor acknowledgements.
The earlier experiment already exercised B01 with helper emulation enabled.

### Default routing control

Wine 11.23 initializes [emulate_modeset to FALSE](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/sysparams.c#L168)
and reads [configuration overrides](https://github.com/wine-mirror/wine/blob/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987/dlls/win32u/sysparams.c#L6116-L6117).
Use a new prefix without writing the helper override. Repeat only the
alpha8 scene on both architectures and compare against alpha8 above.

```sh
K1_CACHE="$B01_TRIAL" bash run.sh "$CLIP_WORK" --b01 --default-routing
K1_CACHE="$A01_B01_TRIAL" bash run.sh "$CLIP_WORK" --a01-b01 --default-routing
```

K1_CACHE optionally supplies the previous trial's measure.zip and
runtime.zip. The launcher verifies both digests before extraction.
Absent archives are downloaded. A mismatched archive stops the run.
No prefix or extracted program is reused. Check the B01 trace, actual
format, transport counters, placements and visible overlap separately.

### Default routing results

The two builds reproduced the earlier remote-only colors on both
architectures without the helper override. B01 showed GGR → BBR → CCR.
A01 + B01 showed GGR → GRR → BRR → CRR. Both selected 10/10/10/0.
All four invocations logged one B01 call, one external swapchain creation,
three queue and three release calls, no counted framebuffer or protocol
errors and zero pending parents in the raise interval. B01 had one
matching parent commit and A01 + B01 had two in each log. This tests
the default routing of these builds on this system.

## K1-N2 quiet visibility

[Separate bundle at b471555](https://github.com/Harvi654/winum/actions/runs/51428629108).
Keep the host unobscured at 100% scale. Each architecture runs local
then remote, about twelve seconds per scene. Record four observations
per scene, including unchanged frames. Use left, overlap, right order.
Label black K and report unexpected colors or flashes separately.

| Phase | Child owner action |
| --- | --- |
| green | Submit green above the red sibling. |
| hidden | Hide the producer without moving, reordering or swapping. |
| shown | Show the same producer without a new GL draw or swap. |
| blue | Submit blue as a recovery control. |

The producer retains its HWND and context. Normal paint processing is
allowed. Neither child explicitly redraws during hide or show. The red
sibling draws only once. The top field records sibling order, even while
the producer is hidden. Visibility is checked separately. Do not assume
that the old green image must return on show. Compare with native results.
The helper acknowledges four steps for two producer swaps. Check actual
transport and attachment lifetimes separately from the visible colors.

```sh
bash run.sh "$CLIP_WORK" --download-only --hide
K1_CACHE="$B01_TRIAL" bash run.sh "$CLIP_WORK" --b01 --hide
K1_CACHE="$A01_B01_TRIAL" bash run.sh "$CLIP_WORK" --a01-b01 --hide
```

For Windows 10 and 11 extract k1-hide.zip separately on each system,
run run-measure.bat and retain result files and exitcodes.txt. Linux
uses the same programs with a separately named helper and no modeset
override. Its raw logs are under hide/ in the fresh trial directory.
The three-swap restack analyzer is for the earlier overlap scene only.

### K1-N2 observations

| System and path | Green | Hidden | Shown without swap | Blue |
| --- | --- | --- | --- | --- |
| Windows 10 and 11 generic GL, local and remote | GGR | KGR | KGR | BBR |
| Wayland local, both variants | GGR | KRR | GGR | BBR |
| Wayland remote B01 | GGR | no visible change reported | no visible change reported | BBR |
| Wayland remote A01 + B01 | GGR | KRR | GGR | BBR |

Order is strip, overlap, control. All eight Windows scenes agreed by
desktop readback (generic format 4, RGB8, depth 16, stencil 8). The
black strip and retained green overlap persisted across both middle
samples. A green overlap alone does not establish that the hidden
producer remained mapped. The underlying red child never redrew.
This measurement used VMs. The dual-boot repeat below agrees.

Wayland colors are manual observations grouped by launch order on both
architectures. The B01 remote report contained only GGR and BBR, so
the two middle samples are not independently known. All four Linux
invocations completed both scenes with ready=4, two queue and two
release calls, zero counted framebuffer and protocol errors. The
10/10/10/0 helper used depth 32 and no stencil. B01 logged two external
swapchain creations per invocation and A01 + B01 logged one. A01
matched the local Wayland visibility sequence. Both middle phases
differed from generic Windows. Keep this distinction open.

Run `python3 -B visibility.py "$B01_HIDE_TRIAL" "$A01_B01_HIDE_TRIAL"`
on the two hide trial directories. Compare requests between release=1
and queue=2. Look for an empty attachment and commit on the wrapper,
then a buffer attachment and commit before the blue frame. The script
numbers external chain creation records and pairs frees by the logged
object and global handle. It includes local subsurface creations for
context. A missing free can be a trace boundary. Object IDs may repeat
across connections and file order does not establish compositor timing.

### K1-N2 attachment evidence

Both architectures showed the following in the remote interval between
the first release and second queue calls. B01 freed the first external
chain and created another. The summary showed no empty attachment on
the producer surface and no destruction of its subsurface in that gap.
Changing the chain did not by itself clear the old Wayland image.

With A01 + B01 the wrapper received an empty attachment and commit,
then the same wrapper buffer ID and another commit. The nested content
surface had no recorded intervening attachment. The single chain was
freed after the second release. The wrapper buffer carries no GL image.
This fits the observed hide and return of green before blue. All four
summaries paired every observed creation with a free. This narrow check
does not establish general resource safety or native pixel parity.

### K1-N2 sibling repaint control

[Build 51433319635](https://github.com/Harvi654/winum/actions/runs/51433319635)
adds one sample while the producer remains hidden. Run the separate
k1-repaint.zip batch on Windows 10 and 11. Use the same Wayland runtime
archives as in the quiet experiment.

```sh
bash run.sh "$CLIP_WORK" --download-only --repaint
K1_CACHE="$B01_TRIAL" bash run.sh "$CLIP_WORK" --b01 --repaint
K1_CACHE="$A01_B01_TRIAL" bash run.sh "$CLIP_WORK" --a01-b01 --repaint
```

Record five consecutive samples per scene, even if colors repeat.
The order is green, hidden, hidden-yellow, shown, blue. Use Y for yellow
(BGR 0000ffff). After the quiet hidden sample, the lower red sibling
swaps yellow once. Confirm yellow on the exposed right before interpreting
the overlap. Yellow at the overlap while hidden would show a fresh lower
frame can replace the old green pixel. Green persisting there despite
yellow on the right requires checking clipping and surface visibility.
Check the strip and overlap independently on show before the blue swap.
In the local scene the sibling context is current during the quiet show.
The producer context is rebound before blue. In the remote scene the
helper retains its current context. The producer still swaps only twice.

### K1-N2 sibling repaint results

The five samples below are ordered left strip, overlap, right control.
Windows files print overlap first. Both builds used RGB10 and default
routing on Wayland. The two Linux architectures agreed within each path.

| Path | Green | Hidden | Hidden after yellow | Shown without producer swap | Blue |
| --- | --- | --- | --- | --- | --- |
| Windows 10 and 11, generic GL, local and remote | GGR | KGR | KYY | KYY | BBY |
| Wayland local, both variants | GGR | KRR | KYY | GGY | BBY |
| Wayland remote B01 | GGR | unresolved | GGY observed during yellow interval | unresolved | BBY |
| Wayland remote A01 + B01 | GGR | KRR | KYY | GGY | BBY |

All eight Windows scenes returned identical desktop samples, with generic
format 4. In the earlier quiet test the hidden overlap stayed green.
Here yellow replaced green while the producer remained hidden. This
supports residual pixels in the generic GL path. The earlier green
overlap alone cannot establish that the producer was still visible.
Showing the producer did not restore its last green frame in these VMs.

Linux observations were manual. The B01 remote report was GGR → GGY → BBY.
Yellow reached the right edge, but the observer saw no KYY interval.
The shorter report cannot independently resolve hidden and shown.
The trace showed a sibling buffer between the two producer submissions.
B01 freed the first external chain and created a second without a recorded
producer detach in between. With A01 the wrapper committed an empty
attachment before the sibling update and remapped before the second
producer submission. One chain served both frames. All four invocations
reported two queues, two releases, no unmatched chain creations and no
counted framebuffer or protocol errors.

A01 + B01 matches the local Wayland control and the native hidden repaint
and final blue samples. Quiet hide and show still differ from the generic
Windows reference. Do not require dropping the retained GL content on
show based on this evidence alone. The following automatic runs cover both the
hidden interval on Wayland and a non-generic Windows pixel format.

### Automatic K1 observations

The Windows 10 and 11 VM summaries from the combined bundle were byte
identical. Each recorded 56 foreground samples across six successful
invocations using generic format 4. On KDE, A01 + B01 (33c2cca, RGB10,
default routing) recorded 56 Spectacle samples. Each row below held for
local and remote scenes on both i686 and x86_64. Each code reads left
strip, overlap, right control.

| Probe and phase order | Windows VMs | KDE A01 + B01 |
| --- | --- | --- |
| Original — green, raised, blue, repaint, cyan | GGR GGR BGR BRR CRR | GGR GRR BRR BRR CRR |
| Hide — green, hidden, shown, blue | GGR KGR KGR BBR | GGR KRR GGR BBR |
| Repaint — green, hidden, hidden-yellow, shown, blue | GGR KGR KYY KYY BBY | GGR KRR KYY GGY BBY |

All six Wayland traces recorded one external chain creation each,
matching queue/release counts (3/3, 2/2, 2/2 per architecture) and no
counted protocol errors. The two platforms agree after sibling repaint
and on every final sample. Six of fourteen phase codes differ per path.
The same differences occur locally, so this comparison alone does not
attribute them to remote routing. The dual-boot repeat below reproduces
the same six differences.

New KDE reports include `visual_local_remote_diffs` for each fully sampled
pair. Entries give phase and local/remote codes. `none` only compares the
two scenes within that invocation. Check exit, routing and trace evidence
separately.

### Automatic B01 control

B01 alone from the same paired build (33c2cca, RGB10, default routing)
completed all six invocations with 56 KDE samples. Both architectures
gave these sequences in the phase order above.

| Probe | B01 local | B01 remote | Different phases per architecture |
| --- | --- | --- | --- |
| Original | GGR GRR BRR BRR CRR | GGR GGR BBR BBR CCR | 4 |
| Hide | GGR KRR GGR BBR | GGR GGR GGR BBR | 1 |
| Repaint | GGR KRR KYY GGY BBY | GGR GGR GGY GGY BBY | 2 |

The local sequences match A01 + B01. Remote B01 differs from local in
14 of 28 pairs across both architectures. After raising red, the overlap
follows the producer through blue, the red repaint and cyan even though
the window order reports red on top. During hide the exposed left strip
stays green. After the hidden sibling repaint, yellow reaches the right
control while green remains over the overlap (GGY). Both the Windows VMs
and A01 + B01 instead show KYY at this point. On show both Wayland
variants give GGY, so sampling only after show would miss the defect.

B01 recorded one external chain creation for original and two each for
hide and repaint per architecture. Queue/release counts were balanced
(3/3, 2/2, 2/2) with no counted protocol errors. These counters alone
cannot establish visibility. The comparison supports keeping A01 for
integration review.

### Windows 10 dual-boot reference

The combined K1 bundle completed six invocations on Windows 10 in dual
boot. All 24 pixel format reports across local, remote and helper contexts
showed format 2, generic=0, RGBA 8/8/8/8, depth 32 and stencil 8. The
probe records PFD_GENERIC_FORMAT, but does not identify the GPU or renderer.
All exits and reported GL error counts were zero.

All 56 foreground samples matched both VM reports, including repeated
phases. The result headings, case lines (including raw desktop colors),
sample lines and completion markers matched exactly. The Windows column
in [automatic observations](#automatic-k1-observations) therefore also
applies to this non-generic run.

The remaining Wayland differences occur in original raised and blue,
hide hidden and shown, and repaint hidden and shown. In particular,
Windows retained KYY on show until the next producer swap. Both local
Wayland and A01 + B01 remote restored GGY. This rules out a VM-only
explanation for these observations. It does not establish a general
requirement to retain stale pixels. Keep A01's ordering and hide fixes
separate from any change to how the last frame is restored. A follow-up
should correlate invalidation and paint delivery with the next swap
before changing shared presentation behavior.
