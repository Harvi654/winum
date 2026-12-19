# Wayland client subsurface clipping

Base `topic/winum-11.23-2` at `144ea4e5aedb584794ced4f9b818ab5baf76158a`
includes local z-order v3 and cursor v4. This is a measurement branch.
The [red sibling on KDE](https://github.com/Harvi654/winum/blob/7e9a28f/docs/wine-repro/winewayland-remote-child-zorder/README.md#physical-rgba8-and-acquire-completion)
extended past its frame. Whether the AutoCAD bottom strip has the same
cause is open. No remote swapchain or CAD installation is needed here.

## Reference

Use `build-measure-bundle.yml` with
`list=docs/wine-repro/winewayland-client-subsurface-clipping/measure.list`.
Verify SHA256SUMS. In a fresh directory on the offline Windows 10 desktop
start `run-measure.bat`. Keep the test uncovered and leave input alone.
Return the two result-client-clip text files and exitcodes.txt.
The regular run advances automatically. With `--step`, press Space after
each printed phase, including the last. Esc or a 60 s step timeout ends
the run as incomplete.

## Geometry and samples

One process creates a black 600×440 popup, a smaller intermediate parent
and an RGBA8 GL child. The child stays 360×280. A magenta 24×24 square at
(12,12) locates the root in compositor captures. On red, a cyan vertical
stripe and a yellow horizontal stripe span source coordinates [80,120).
Their intersection is white. This pattern distinguishes a crop from
scaling the entire image into a smaller destination.

| Phase | Parent x,y / size | Child origin | Swap count |
| --- | --- | --- | --- |
| full | 128,112 / 360×280 | 0,0 | 1 |
| inset | 128,112 / 240×160 | −60,−60 | 2 |
| move-quiet | 240,176 / 240×160 | −60,−60 | 2 |
| shrink-quiet | 240,176 / 160×120 | −60,−60 | 2 |
| shrink-draw | unchanged | unchanged | 3 |
| outside-quiet | unchanged | 200,−60 | 3 |
| restore-quiet | 128,112 / 240×160 | −60,−60 | 3 |
| restore-draw | unchanged | unchanged | 4 |

Read each RGB triplet as RRGGBB. The hit string uses C for the GL child,
P for the intermediate parent, R for the root and ? for other windows.
Both fields use these parent-relative positions with width w and height h:

1. (12,12), (40,12), (12,40), (40,40), (100,100) sample the pattern.
2. (−16,72), (w+16,72), (72,−16), (72,h+16) straddle the four edges
   from outside. (w−12,h−12) is inside the lower right corner.
3. (228,72) probes the displaced child in outside-quiet.

An exit of zero records completion only. Quiet phases request no swap.
Distinguish the old pixels left after a move from the result after redraw.
A dash means unavailable desktop readback. On Wayland use compositor
output independently of GetPixel and hit testing. Windows observations
will supply the reference before any driver change.

## Compositor comparison

[Bundle 50115057738](https://github.com/Harvi654/winum/actions/runs/50115057738)
was built from `d3f4dee`. The CI replay checks the bundle and Wine archives
and records the same points with the same EXEs. It runs nested Weston on
a private Xvfb display for host readback. Wine runs with DISPLAY unset and
the Wayland driver selected. The two runtimes are the collection at
`144ea4e` and the separate remote ordering experiment at `e01445d`.
The measurement uses local GL in both. The CI color control requires a
nonuniform pattern on the full-size child. The workflow records observations
without assuming Windows pixel values.

## Source boundary

In Wine 11.23 and in the inspected upstream tree
[`20985bcfce`](https://github.com/wine-mirror/wine/tree/20985bcfce5fe4721ede1617a1a3c0ad67b40b07),
`get_client_surface_rects` in win32u/window.c maps the present or client
rectangle relative to the root. It does not intersect each intermediate
client rectangle there. In winewayland.drv/wayland_surface.c,
`wayland_surface_reconfigure_client` positions the subsurface and sets its
viewport destination. The source crop used for a window SHM buffer is
separate. Changing destination size alone would scale the pattern.

Any proposed fix must account for source bounds during resize, an empty
intersection, reuse after a quiet restore and the parent's commit. Keep
Win32 geometry queries and waits outside win_data_mutex. Verify actual
buffer dimensions before setting a viewport source. Preserve existing
sibling order, popup placement and the unclipped local control.

## Observations on 2026-12-17

[Weston run 50115484832](https://github.com/Harvi654/winum/actions/runs/50115484832)
checked both executables and completed eight phases on both architectures
with each runtime. All four sequences of compositor RGB and hit targets
matched. The Windows comparison follows below.

| Phases | Outside samples (left, right, top, bottom) | Hit at these points | Displaced probe (228,72) |
| --- | --- | --- | --- |
| full | black on all four | root | red |
| inset, move-quiet | red on all four | root | red |
| shrink-quiet, shrink-draw | red on all four | root | red |
| outside-quiet | black on all four | root | red, hit root |
| restore-quiet, restore-draw | red on all four | root | red |

In the six partially overlapping phases the first four samples were red,
cyan, yellow and white. The stripes kept their source positions. In
outside-quiet the child and parent rectangles are disjoint. The point
(228,72) relative to the parent still showed the child. These observations
establish a local overhang on Weston even without the remote ordering
experiment. They do not measure the cause of the AutoCAD strip.

SHA-256 of the bundle's SHA256SUMS file as checked in CI:
`7de476102041f5caa1dfa7a0b4c2b725f46afd765462ace3ae337c68fa8e1ffc`.

## Windows 10 offline VM, 2026-12-17

Both results from 50115057738 were identical, with exit 0, RGBA8,
depth 32, stencil 8, eight phases and four swaps. The outside samples
were black on every phase. Move and shrink retained the pattern without
another swap. Fully outside and quiet restore were entirely black,
even though hit testing returned to the child at restore. The next
draw restored the unscaled pattern.

windows-reference.txt contains only phase, swap count, hit string and
eleven measured colors. Run python3 compare.py PATH/TO/observations.txt
on the output of ci.sh. On the recorded Weston baseline the comparator
rejects seven phases per architecture. The full phase, hit strings and
swap counts all matched. Changing the colors to the Windows fixture
passes. This comparison checks the settled samples only.

## Candidate v1 on Weston and physical KDE

[50122134381](https://github.com/Harvi654/winum/actions/runs/50122134381)
built f0475d2. Each architecture matched Windows at all eleven points in
each of the eight phases, including hits and swap counts. The six partly
overlapping phases include restore-quiet, where all eleven points were
black on Windows and the candidate. The earlier red overhang results
above describe the two pre-clipping builds.

For a physical check launch `bash trial.sh` from this directory in a
Plasma 6 Wayland terminal. Each invocation downloads and verifies the
candidate and probe into a new /mnt/nvme/clip-kde.* directory. It creates
a disposable prefix, leaves CAD prefixes untouched and stops only the
test server. The default is x86_64. The optional argument i686 repeats
the same check for 32-bit GL. Leave the window visible and focused.

Press Space once after each settled phase, including the last. Expect
the red rectangle to get smaller, move, shrink again and stay the same
during shrink-draw. Outside-quiet and restore-quiet should both leave
only the magenta marker on black. Restore-draw should bring back the
pattern. Note any flash, strip beyond the edge or change of scale. Report
the display scale, the two final summary lines and any differing phase.
GetPixel may be unavailable. No screenshots or logs are needed.

## Physical KDE result

KDE Plasma 6 Wayland, x86_64, f0475d2 from 50122134381. The maintainer
reported the expected appearance, including the black frame, magenta
marker and marked red child. Eight phases and four swaps completed with
exit 0. Hit targets matched the reference. RGBA8, depth and stencil zero.
Desktop RGB was unavailable. The scale was not recorded.

The original runner flagged four messages. All four reported limited
clipboard functionality because optional zwlr_data_control_manager_v1
was unavailable. Wine 11.23 emits this at wayland_process_init. The
runner now reports this exact diagnostic separately. Other driver and
protocol errors still fail the check. No CAD behavior follows from this
local measurement.

### AutoCAD remote GL check on KDE

Close all sessions using /mnt/nvme/acad-wl. From the repository root run

```bash
unset GH_TOKEN
export CLIP_WORK="$(mktemp -d /mnt/nvme/remote-clip.XXXXXX)"
bash docs/wine-repro/winewayland-client-subsurface-clipping/acad.sh
```

The runner verifies remote-clip-wine from 50168231548, selects ANGLE GL,
and temporarily enables EmulateModeset for msedgewebview2.exe. After a
forced termination close the session and run `bash "$CLIP_WORK/restore-registry.sh"`
if that file remains. Keep the runtime until recovery completes.

Open a drawing from Recent. Check the status strip before moving the mouse
and again after Start → drawing. Look for leftover Home pixels. Time the
first open and close. With the drawing idle, press Esc once without a
selection or active command. Wait for recovery. Separately click the
AutoCAD command line without pressing Esc. Time each pause independently.
For a diagnostic run, align each input with the owner thread state and
swapchain events. The clipping counters alone cannot do this. Report KDE scale
and the final counts only. Crop events record viewport changes, not visible
pixels. Compare on the same display and scale.

### Idle Esc and command line timing

Run `bash acad.sh pause` with the same CLIP_WORK and pinned package.
Keep the session short. AutoCAD key and cursor tracing may log typed input
locally. Do not type private text or sign in during this run. Share only
the filtered summary.txt. The ordinary acad.sh mode keeps its previous
debug channels.

Open a drawing from Recent, wait for idle, then press Esc once without
a selection. Leave the mouse still. After at least 12 seconds and full
recovery make the very next left click in the AutoCAD command line.
Wait another 12 seconds or until recovery, whichever is later, then close
normally. Report observed durations separately.

Wine 11.23 timestamps come from the low 32 bits of the server tick count
(CLOCK_BOOTTIME in ms on Linux). pause.py samples the Linux process leader
of the launcher's acad.exe child every 100 ms using procfs. This does not
prove that this thread owns a particular HWND. A missing wchan is unknown.
The interval from the last sample to launcher return includes cleanup and
sampling error. It excludes registry restoration and log analysis.

The report selects Esc down and the next left down at the Wayland driver.
It cannot identify the clicked control or when a window procedure ran.
Each window ends at the next selected input type, ten seconds or launcher
exit. CPU time and kernel wait samples describe that window, not measured
freeze duration. The longest overlapping completed acquire of at least
100 ms and matched queue-to-present interval are reported across chains.
A negative start delta means the interval began before input. A destroy
entry can involve any chain. Temporal overlap alone cannot establish cause.

### Compare a saved pause run

Run `python3 pause.py compare /path/to/acad.RUN` on the same host. This
reads leader.tsv and the application log without launching Wine. Offsets
are relative to each driver input. Compare four seconds before input,
two four-second intervals during the reported pause, and four seconds
afterwards. These reference intervals may include other application work.
An active sample has a positive CPU tick delta from the previous sample.
ntsync counts sampled sleep locations. Neither metric counts wait calls.
Trace counts cover all chains and count entries, including unsuccessful
create attempts. Clip counts remote bounds checks.

### Wait results for one idle Esc

Run `bash acad.sh waits` in the same setup. This mode enables verbose
AutoCAD sync, key, WGL and Wayland tracing. Allow disk space for the
local log. Do not type private text. Do not share raw logs. Open a drawing
from Recent, let it settle for ten seconds, press Esc once, leave it alone
for at least 15 seconds and until responsive, then close normally. Report
the duration separately. Omit the command line click for this run.

Reprocess with `python3 -B waits.py /path/to/autocad-TIMESTAMP.log`.
The four-second bins use the first AutoCAD Wayland Esc press as zero.
First load is a proxy for the startup thread. The other roles identify
the threads with the most GL owner create entries and restack snapshots
observed up to the analysis cutoff. Roles can coincide. A restack snapshot
can occur without a visible change.

Wine 11.23 ntdll logs NtWaitForSingleObject and NtWaitForMultipleObjects
entries and returns on the sync channel. Count returns by completion time,
including immediate polls. Timeout means STATUS_TIMEOUT (0x102). Split
elapsed time of paired calls across bins. The top field groups the largest
total by wait function, argument group and status without printing handles.
Durations use millisecond timestamps and include scheduling and tracing
overhead. Nested calls can overlap. Unpaired waits at cutoff have no
duration attributed. Zero counters cannot rule out other blocking paths.

For a longer pause, pass the saved waits directory to
`python3 -B waits.py /path/to/acad.RUN`. The report now covers up to
32 seconds after the first Esc. It prints whole completed calls of at
least 250 ms overlapping that interval, up to 12 groups and 32 examples
per group. The first number in each pair is the signed offset from Esc
and the second is elapsed time, both in milliseconds. Slot labels are
per-thread aliases for numeric handles, which can be reused. pre_calls
counts returns on the same argument group in the preceding four seconds,
including polls. with_signal counts calls overlapping a same-process
NtSetEvent, NtReleaseSemaphore or NtReleaseMutant entry on a matching
handle after Esc. This does not identify a kernel object or prove which
operation woke the thread. Signals through aliases, other processes and
server-side changes may be invisible.

### Identify delayed message replies

Use `bash acad.sh messages` with the same package and a settled drawing.
Press Esc once, wait for at least 30 seconds and full recovery, then close.
This mode enables msg on acad.exe and msedgewebview2.exe and key on
acad.exe. It omits verbose sync tracing. The logs can be large and contain
input and message data. Do not enter private text. Share only the summary.

`python3 -B messages.py /path/to/autocad-TIMESTAMP.log` reads the saved log.
The first AutoCAD Wayland Esc starts a window of about 40 seconds. Wine
11.23 win32u/message.c logs the send and retrieve_reply on the sending
thread. Pair by the latest identical thread, window, message and parameters.
Nested identical sends and sends without replies can make timing ambiguous.
The reply status is read directly even for unpaired replies. 0x102 is
STATUS_TIMEOUT. The output shows errors and successful pairs taking at
least 250 ms, up to 20 groups with 24 examples each. Times are reply offset
from Esc and estimated call duration. A question mark means no matching send.
First load is a startup thread proxy. Window aliases are local to the run.
seen_in uses the last observed ordinary message dequeue for that numeric
window as a hint only. Handle reuse or missing traces can mislead it.

### Palette timeouts across a saved messages run

Run `python3 -B palette.py /path/to/acad.RUN` on the existing messages
directory. Reply times define the periods before Esc, the first ten
seconds from Esc and the remainder. These are not markers for file open
or shutdown. The sum of paired timeout durations across sender threads
can include overlap. Only inter-thread palette queries appear here.
A same-thread WM_QUERYNEWPALETTE can be absent even when it triggered
the broadcast. Distinct wParam counts refer to timed-out notifications.

The report labels targets in order of timeouts in the first ten seconds
and then adds other targets. It looks for ordinary dequeues for the same
numeric window throughout the log. A match with a WebView2 executable
load is a lead. It cannot prove ownership at send time, since handles can
be reused. Unknown includes windows whose process or queue was not traced.
Share only the summary.

Use `python3 -B palette.py --compare /path/to/acad.ORIGINAL` to read that
run and the sibling with the next later summary.txt modification time.
Both must be messages runs. If Esc is absent, a unique acad.exe load
identifies the process and the whole run is summarized. Aliases start over
for each run. Times are milliseconds from the first selected log record.
Bursts group paired startup-thread palette timeouts with gaps up to 250 ms.
The last twelve dequeued left clicks and close requests (WM_CLOSE or
SC_CLOSE) are timing hints. A marker need not be a document or application
close and same-thread sends can be absent. The last msg trace is not an
exit marker.

### Activation palette candidate

After the package job of [50321031532](https://github.com/Harvi654/winum/actions/runs/50321031532)
succeeds, use `bash acad.sh palette` with the same CLIP_WORK and idle prefix.
This selects palette-wine from 264edca in a separate package directory.
It verifies the archive against the CI checksum and matches six patch
hash prefixes in BUILDINFO. The earlier messages mode remains the control.
The same input and message trace precautions apply.

Open a drawing from Recent. After ten seconds idle press Esc once and wait
at least twelve seconds, longer if needed. Click the command line, wait for
recovery, switch Start → drawing and check the status strip. Close normally.
Report the summary and perceived delays separately. Check the Esc marker,
native driver, registry restoration, Home rendering and palette timeouts.
Zero replies without a working message trace are inconclusive.

### Command Line flash after Esc

Run `bash "$CLIP_TEST" popup` with the same CLIP_WORK as the palette
trial. This reuses the 264edca combined package. In a test drawing let
the UI settle, tap Esc twice at least three seconds apart, wait three
seconds and exit. Use no private text. Keep raw logs local.

The summary reports the first occurrence of each distinct position,
show/hide, role update or configure per window in the two seconds after
each Esc. Window labels are local to the run. The previous role is the
last observed update and can be stale across hide or destruction.
A top-level configure does not report the compositor's screen position.
Compare the requested window rectangle with the observed flash and look
for a temporary top-level or an owner change before proposing a fix.

In the 264edca trial the 1154x27 strip at (383,980) switched from
subsurface to top-level and back at +12/+35 ms and +5/+33 ms after
two Esc events. Its rectangle stayed fixed. The smaller popup kept
the strip as its parent. The two top-level configure sequences support
the placement hypothesis but do not report the physical position.

Use `python3 -B popup.py --roles /path/to/autocad-run.log` on an existing
popup trace. It includes the last same-thread WindowPosChanged flags
for that window since Esc, even if the rectangle did not change.
For a non-child window, activation_rule=1 means Wine 11.23 would take
the early managed branch because neither SWP_NOACTIVATE nor
SWP_HIDEWINDOW is set. Zero leaves the active HWND, styles, managed
owned windows and owner surface availability to investigate. The last
position is a correlation, not a call stack.

Both Esc events had 0x3c17 on promotion and 0x1c on return. Both
include SWP_NOACTIVATE. Neither requests fullscreen. The separate
hwnd == get_active_window() check can still succeed. Wine 11.23
win32u/window.c also moves owned windows with flags compatible with
0x3c17 after redundant z-order and client changes are suppressed.

Run `bash "$CLIP_TEST" activation` with the same two taps. This adds
acad.exe trace+win to the popup trial. Use only a test drawing, no
private input, and keep logs local. The summary shows per-thread
set_active_window requests (previous to requested, success unknown),
owned-window moves and the last observed style/ex-style. Labels
are local to each run. A later request's previous HWND can help
confirm a successful activation. If the sequence remains ambiguous,
trace the actual managed branch and owner surface before changing
policy. Preserve normal activation, keyboard focus and real dialogs.

The activation run at 264edca saw W1 to W2 requests on T1 before both
owned moves and promotions. T6 restored the subsurface after 11 and
41 ms. On the first Esc this preceded T1 requesting W1 with W2 as
previous by 3 ms. Wine checks the calling thread's active window.
Thread input can be shared, so the trace alone cannot identify the
return branch. Group repeated moves to keep later requests visible.
The style fallback uses the position trace or the Wayland config
inside a matching surface update. Extended style can remain unknown.

Proposed winewayland-owned-popup-placement test: activate a borderless
owned popup with a focused edit, restack its owner, then return focus.
Check geometry, focus and typing, including an owned nested popup.
Compare with a captioned dialog and an unowned window. Measure Windows
first. If activation alone promotes the strip, preserve an existing
subsurface with the same live owner during a no-activate restack while
keeping the other management criteria and normal Win32 activation.
