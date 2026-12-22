# Owned popup placement on native Wayland

Measurement only. Release base 144ea4e5aedb584794ced4f9b818ab5baf76158a.
[Bundle 50487893530](https://github.com/Harvi654/winum/actions/runs/50487893530)
was built at 50a0787. Rebuild with
`bash scripts/build-measure-bundle.sh out docs/wine-repro/winewayland-owned-popup-placement/measure.list`.

In the combined 264edca trial the 0x96000000 strip remained at the same
Win32 rectangle after two Esc presses. T1 requested activation and moved
the owned strip with flags 0x3c17. It became a top-level until T6
updated it with 0x1c after 11 and 41 ms. T1 then reported the strip
as previously active. Both flags include SWP_NOACTIVATE. Wine 11.23
also checks the calling thread's active window. Shared input, other
management criteria and owner availability still need consideration.
The placement defect concerns the application menu opened by the A
button (CAD issue 9). Options is a separate dialog and serves only as
a regression control. The maintainer reports that the menu opens in
the upper left on Windows. The Wayland capture shows a roughly 422 by
566 pixel menu centered horizontally, with its left edge near x=749
in the supplied image. The capture is cropped. Use its dimensions to
identify a possible match, never as absolute desktop coordinates or
as a driver rule.

Check the menu independently of the Command Line strip. A solution
preserving an existing subsurface during restacking would not cover
a menu that starts life as a top-level. Compare its initial visible
Win32 rectangle, owner, styles and role with the actual location.
Keep captioned dialogs and unowned windows as controls.

## Offline Windows 10

Run run-measure.bat in a fresh bundle without input. Both widths exercise
the strip, edit focus, nested popup, owner restack and return, then an
upper-left owned popup, captioned owner-disabled control and unowned
control. The edit receives one synthetic WM_CHAR only when focused.
These are generic windows on one thread. No AutoCAD or network required.
The captioned control is not a reconstruction of the Options dialog.
Pixel is COLORREF, ffffffff means unavailable. Exit zero means the
sequence completed. Retain the two result files and exitcodes.txt.
For optional observation of a real, already available offline AutoCAD
instance run `owned-popup-x86_64.exe watch` separately. No installation
or sign-in is needed for the synthetic test.

## Combined KDE trial

Set CLIP_WORK to the previous remote-clip directory under /mnt/nvme.
Close other acad-wl processes. Run `bash acad.sh` here in an interactive
terminal. The wrapper verifies the palette archive, BUILDINFO and bundle,
copies the probe under drive_c, and restores WebView2 EmulateModeset on
exit. If interrupted, check restore-registry.sh before another run.
Use a test drawing only and keep all raw logs local.

With a drawing ready press Enter in the terminal. Return to AutoCAD.
During the 45 second sample open the A menu, wait five seconds, click
Options, wait five seconds, cancel. Repeat once if possible. Avoid
dragging windows. Record physical placement of each separately and
whether upper left means the screen, frame or drawing area. After the
watch ends close AutoCAD. Return only summary.txt and exit statuses.

The observer polls visible top-level windows of one acad.exe every
100 ms. W0 means no owner. It does not read their text or sample pixels.
It can miss brief flashes and child-only UI. The filter reports distinct
states and possible driver roles at matching rectangles across the run.
Multiple matches are ambiguous. A configure or a Win32 rectangle cannot
establish where KWin displayed a top-level window. Keep activation and
placement separate until measured. The observer itself makes no driver changes.

## First measurements and follow-up

Both offline Windows 10 outputs at 50a0787 are byte-identical. Both
exit codes were zero. All seven samples hit their target. The strip
remained at (120,440) through activation, restack and return. The edit
had focus and length one after the synthetic character. The nested
window was at (160,404). The three upper-left cases stayed at (62,92).
These samples measure settled states, so they cannot exclude a transient.

The native Wayland 264edca trial had 47 observations without truncation.
W2 was the 1920x1040 owner. At 3437 ms the foreground W8 was owned by
W2, style 16080000/00000000, rectangle (0,28)-(424,596), one matching
top-level. The nearby W7 was a separate 40x24 subsurface. The screenshot
shows the application menu centered. W9 and W10 appeared after the owner
was disabled and had a caption, style 94cc00c4/00010101 and rectangle
(604,252)-(1316,789). Both matched that rectangle. Keep these controls
managed. The Command Line strip in this run had 96000000/00080000.

The original owned-menu probe has WS_POPUP. W8 has WS_SYSMENU but
neither WS_POPUP nor WS_CAPTION. The eighth phase sets that style
before showing the window and reports the resulting bits. Windows 10 returned 16080000/00000000 on both widths.
The eight-phase outputs match byte for byte, both exit codes are zero.
The two owned menus were active at (62,92), with hit_self=1 and
pixel_bgr=005ab420. The active strip retained edit focus and length one.

On the combined native Wayland baseline both widths promoted the strip
on active-restack. Both owned menus went top then sub and reported
active=root focus=root. The captioned and unowned windows stayed top
and active. All requested rectangles matched and all hit tests passed.
GetPixel returned ffffffff throughout, so the baseline supplies no
pixel evidence. No physical location was reported for the last phase. No user-specific identifiers are used in the test.

Use `bash baseline.sh bundle` for the eight-phase [bundle at edf2c6c](https://github.com/Harvi654/winum/actions/runs/50489041148).
Copy only the new bundle directory to the offline VM. Run the batch
file again in that fresh directory. Compare application-menu, the
actual style bits and the completion lines on both widths. The older
watch runner remains pinned to the original bundle.

Use `bash baseline.sh` for the same EXEs with the verified 264edca
Wine package under KDE. It creates a separate prefix, prints role
transitions and stores logs outside the source tree. No CAD launch
is involved. Record whether the last green rectangle appears at the
owner's upper left or in the center. Win32 hit tests and GetPixel
alone do not establish physical placement on Wayland.

## Candidate trial

After [the candidate package](https://github.com/Harvi654/winum/actions/runs/50490039904)
is available, use `bash baseline.sh candidate` in this directory first.
The runner checks the package checksum, commit, base and seven patch
hash prefixes. It never substitutes the normal build. Check both widths
for active=self on the menus and no promotion of the strip. Verify
physical placement on KDE separately. Captioned and unowned controls
should retain top-level roles.

Then use `bash acad.sh candidate` on a test drawing. Check repeated
Esc, Command Line typing and focus. During the watch interval check
A, keyboard search, dismissal, reopen, Options and Cancel. Report
any unexpected behavior, including loss of focus on switching back.
The observer is the original pinned watch executable.

## Candidate 0f42b82 observations

On KDE both widths completed all eight phases without a protocol
match. The strip remained a subsurface with edit focus on restack.
Both owned menus stayed subsurfaces and the framed and unowned
controls were top-level. The ordinary popup now stayed active, but
application-menu still had active=root focus=root where Windows
reported active=self focus=other. Do not treat exit zero as a pass
for this assertion. The focus helper labels a panel as "other".

In two real AutoCAD samples the foreground A menu at (0,28)-(424,596)
matched a single subsurface. The observed Options dialog in the first
run matched a top-level. The maintainer confirmed the A menu now
opens in the upper left. Esc records Cancel in the command history
at the bottom without a center flash, matching Windows. Drawing open and
close were responsive. Application exit was slow once and normal on
the second run. Both launchers and observers exited zero.

Command suggestions are a separate owned layered no-activate tool
window below the strip in the ownership tree. Their left edge matches
the text entry. The 320-wide popup initially extended 74 and 122 pixels
below the strip's top edge in the two runs. Both sampled corrections
were 101 ms later. This is the polling interval, not a measured delay
in the compositor. The maintainer reports that the screen catches up
only on mouse motion.

Run `python3 -B suggestions.py FIRST_DIR SECOND_DIR` on these saved
100 percent scale trial directories. It matches observer rectangles
against the complete local driver trace. win_y is a WindowPosChanged
coordinate. send_y is the relative coordinate traced immediately
before wl_subsurface_set_position and the owner's commit in Wine
11.23. A correctly aligned list ends at relative_bottom=0. Repeated
coordinates are collapsed. The gap is measured since the most recent
distinct matching position, not a protocol acknowledgement. A trace
can end or a window disappear before a send. launcher_minus_log_s
compares file modification times only. It cannot time the user's
close request or place a thread in a particular wait.

### File dialogs on the move trial

On 2b0f1e5 the maintainer confirmed the suggestions align and the A menu
opens correctly. The suggestion bottom and strip top both measured 977.
Start > Open, Save As and Save showed a centered command strip behind the
dialog. Open from a drawing kept it at the bottom. KDE showed a separate
strip thumbnail. Do not infer the driver role from the thumbnail alone.

Run `python3 -B dialogs.py /path/to/acad.run` from this directory. At 100%
scale this selects approximate strip and file dialog sizes. W aliases are
observer samples during 45 seconds. D aliases group driver events by PID
and HWND over the whole trace. Their clocks and numbering are independent.
A missing observed window does not imply destruction. The original watch
had no matching file dialog. Check the full trace for strip promotion even
when Win32 y stays near the bottom. If needed, repeat with Start Open,
drawing Open and Save As in order, cancelling each. Check the dialog owner
and whether the root is disabled before changing managed-window rules.

The first 2b0f1e5 summary had six strip-sized driver aliases, all sub,
and no matching file dialog. The disabled strip alone did not establish
promotion. Use `bash acad.sh move dialogs` with Start ready and no drawing
open. Press Enter in the terminal and within 45 seconds use Start Open,
Cancel, New, drawing Open, Cancel, Save As and Cancel. Leave each dialog
open for about two seconds. Do not save. Report the filtered output and
which dialogs showed a centered strip. Size classes are approximate.
The filter also includes the likely main window and foreground framed
windows so the observed owner and enabled state can be checked.

### Dialog ownership control, 2b0f1e5

Start Open showed the centered strip. The observer saw root W1 owning
strip W2 owning dialog W3. The strip was initially foreground and disabled.
The driver recorded one strip sub to top transition with flags 0x1c
at y=1010, 5 ms before a 650x472 toplevel. Drawing Open and Save As
both had W1 as direct owner in this run. The strip stayed at y=977.
Root and strip were disabled in all three cases. Save As was intermittent
across runs. The driver and observer do not share window aliases.

Inspect both the active-window disabled-owner check and has_owned_popups
in is_window_managed. The latter requires an already managed owned window.
The trace alone does not establish which test returned true.
Run baseline.sh move modal on KDE and run-measure.bat from the same
50519424525 bundle on Windows. The two cases use the same disable sequence.
Compare placement while disabled and after mapping the framed popup.

For slow exits run exit-timing.py on saved trial directories. File write
intervals include user time after the watch. Trace gaps include inactivity.
A root-sized HWND is a heuristic at 1920x1040. None of these markers
is the close click or proof of a wait inside a particular component.

### Modal candidate and shutdown observations

Trial [50520123223](https://github.com/Harvi654/winum/actions/runs/50520123223)
adds winewayland-disabled-owned-popup after the move patch. After the
package succeeds, run baseline.sh modal modal, then acad.sh modal dialogs.
Check both strips stay at the bottom and framed windows remain separate.

In the slow move trial a gap of 82690 ms between driver events ended
1664 ms before the last timestamp. A root-sized destroy followed 506 ms
after the gap. Both runs had about 1.1 s between final log and launcher
writes. The slow interval precedes that teardown marker, but the trace
does not timestamp the user's close request. Do not equate silence with
a specific timeout. Dialog runs now sample the launcher child's leader
every 200 ms after the observer finishes. Close promptly then. This is
a thread-state summary, not an identification of the blocking call.

### First Cancel and slow shutdown on d2569db

Run `python3 -B modal-tail.py /path/to/slow-trial` here to compare the
first two file-sized dialogs with the next observed trial by windows.txt
mtime. An explicit second directory overrides discovery. This reads saved
logs only. Negative times precede the first matching toplevel event.
Disabled is the strip's own style when available, not its owner's.
Role requests and HWND destruction do not timestamp compositor presentation.

The slow session sampled the process leader in ntsync_schedule 490/502
times over 100320 ms with 3970 ms CPU. The interval starts after the watch,
not at the close click. This cannot identify the waited object or establish
one uninterrupted wait. The maintainer reported a normal second shutdown.

### First Cancel comparison on d2569db

Both sessions showed a single strip promotion. The slow session had four
file-sized dialog handles, the fast one 21. Times below are driver event
deltas in milliseconds from the first dialog's hide request.

| Run | Strip top, enabled | Dialog destroy | Strip hide | Strip destroy |
| --- | ---: | ---: | ---: | ---: |
| Slow | 2 | 13 | 47 | 56 |
| Fast | 2 | 12 | 46 | 54 |

Both promotions used 0x3c17. The strip already lacked WS_DISABLED, so
the first candidate's guard no longer applied. The parent style at that
exact instant is unknown. The second Cancel in each trace had no promotion.
The short interval until strip hide is not a measurement of displayed frames.
A focused test should hide the framed dialog, re-enable the strip while the
dialog still exists, then destroy the dialog. The existing modal probe
destroys it first. Do not remove the disabled-owner guard globally.

The fast run returned exit_leader=unavailable. The observer now looks up
the leader during the watch and separates an early exit from missing samples.
Counts still only cover the post-watch interval, not the exact close click.

### Cancel control and optional close diagnostics

Run baseline.sh modal cancel with the current modal build. The last
argument selects [29c303c](https://github.com/Harvi654/winum/actions/runs/50529679802).
Use the same fresh bundle in the offline Windows VM. Each hidden-live
sample is taken while the dialog HWND still exists. Root-first and
strip-first cover the two owner enable orders. The 700 ms observation
deliberately extends the original interval. Check the strip visually.

After [the new package](https://github.com/Harvi654/winum/actions/runs/50529789772)
is available, compare baseline.sh cancel cancel and run acad.sh cancel
diagnose. Use only a blank drawing. Repeat Start Open and Cancel six times,
then check drawing Open and Save As without saving. Close promptly after
the observer ends. Local sync logs can be large and affect timing. Share
only summaries, never raw logs. The original dialogs mode remains available.

The summary counts remote bound updates as visible/empty/unavailable in
the range from 100 ms before to 250 ms after each map and hide. These are
process-wide hints, not compositor frames. The strip counter counts top
requests, not distinct transitions. Waits are paired per thread and API.
The post-watch portion of returned waits of at least 100 ms is aggregated.
A pending wait has no matching return. Nested calls can overlap. The
root-position thread is estimated from 1920x1040 window events. Compare
it with first load and the separate Linux leader samples. The marker is
the watch end, not the close request. This mode does not trace keystrokes.

### Cancel trial follow-up

Re-run close-summary.py on the existing diagnose directory. A negative
last_wait_event_ms means the last parsed wait preceded watch completion.
None means there was no parsed wait event. The original filter clamped
negative values to zero. The post-watch counters still exclude earlier
responses. The full return count and longest completed waits (at least
100 ms before clipping) use the saved trace, including early exits.
Tail durations are clipped to the 120 seconds before the last destruction
of a window previously sized 1920x1040. This can include normal user idle
time. It is not a measurement from a close request.

The extra opening counters use the same -100 to +250 ms interval. They
count restacks/client placements/retry exhaustion, large client geometry
updates on a root-sized window/large shared-memory attachments, and
remote viewport crops/resets. These process-level proxies cannot establish
a display frame, a specific WebView or actual container mapping.

### Intermittent grey background during Open

On KDE with 2c34475, the first and approximately sixth Open flashed.
All first seven dialog maps had only visible remote bounds, no exhausted
restack retries and no viewport changes in the -100..+250 ms window.
Cases 4/5/6 had 14/14/15 restacks and identical placement, large geometry
and large SHM counts (2/12/2). These counts cannot identify a lost frame.
The main window was destroyed 2316 ms before the observer finished.
Of 41711 paired waits on the root thread, the longest in the final window
was 1680 ms, ending 64092 ms before destruction. No long timeout was
observed there. This fast exit does not explain the separate slow exits.

The isolated open-flash debug workflow adds owner map, detach, painter
order and GL swap events to the Cancel build. No pixel capture. Keep all
raw traces local. The trace is excluded from release builds.

Use `bash "$POPUP_TEST" flash flash` with run 50537552413 (ec0b75e).
Start with no drawing. After Enter, repeat Open, wait two seconds,
Cancel, wait two seconds, up to eight times. Note the Open numbers
with grey backgrounds. Close after the watch ends. There is no +sync
in this trial. For each file dialog the indented line counts events
within +/-500 ms of its first top-level request. Large placements are
at least 1500 by 600. Changes include up to twelve timestamped events
across the process, including small remote windows. An unmatched swap
at a window boundary can simply have returned outside it.

KDE trial ec0b75e (50537552413), seven Start Open/Cancel cycles.
The observed grey flashes on 1, 4 and 6 coincide with process-wide
detach to select gaps of 358, 286 and 309 ms. The four clean cycles
had gaps of 2, 3, 3 and 3 ms. No strip promotions, remote frame drops
or viewport changes were seen in the sampled intervals. Exit felt
normal. The 17.4 s sampler span starts at watch completion, not Close.

Run `python3 -B close-summary.py --handoff "$LOG_DIR"` on that saved
flash run. Compare the old and new child handles, client addresses,
last swap before detach and first swap after detach through +500 ms
from the dialog request. Map and swap offsets are from detach.
Commits cover all traced restacks in the process. Address equality
alone cannot exclude allocator reuse. Destroy and update counts use
driver records strictly between detach and select in log order.

In this trial wayland_update_remote_client logs select *before* evicting
a previous client. Detach first suggests checking the separate path
through use_window_client_surface(FALSE), which detaches a remote surface
even when caching it. Confirm the window and surface lifetime before
changing this path. A true hide, destruction or reparent must still
remove the obsolete content.

### Remote frame handoff trial

Run 50543201010, commit d13a6ba, preserves the flash trace on top of
the Cancel package. Paired L2 runs omit the trace on both sides.
Use `bash "$POPUP_TEST" handoff flash` with the same Start-only sequence.
Compare `python3 -B "$POPUP_DIR/handoff-check.py" "$LOG_DIR"` on the saved
ec0b75e baseline. Check the physical image even if the gap check passes.
Keeping a container attached cannot guarantee that EGL keeps the pixels.
After the watch, also check opening a blank drawing, Start and back to the
drawing before closing without saving. The sampler includes that time.

KDE results for the same Start Open/Cancel sequence with WebView2 on GL

| Instrumented run | Visible flashes | Long gaps (at least 100 ms) | Strip top-level requests |
| --- | --- | --- | --- |
| 50537552413 (ec0b75e) | 3/7 | 3/7 | 0 |
| 50543201010 (d13a6ba) | 0/7 | 0/7 | 0 |

On the candidate, cases 2 and 6 had no mapping transitions in the
sampled window. The other five selected the replacement, detached the
old surface and mapped the new one within the same timestamp millisecond.
All seven swap calls returned. The checker reports zero for a detach
at or after the swap request. Physical observation confirms no grey
flash. The new drawing opened and switching back to Start worked.
The launcher exited with status 0 and the registry was restored.
The 36.453 s post-watch span includes manual checks and cannot measure
shutdown latency. The sync trace was disabled.

### Repeated desktop sessions and intermittent shutdown

From a Plasma terminal with CLIP_WORK and POPUP_TEST set as above, use
`bash "$POPUP_TEST" handoff repeat 5` for up to five launches (1–20).
This reuses the verified d13a6ba handoff runtime within the batch, preserves
the existing acad-wl prefix and uses the same ANGLE GL setup. The binary
includes the debug patch. Only error channels are enabled for the launcher.
There is no timed observer, screenshot, keyboard trace or sync trace.

Work normally on test copies, save and resolve prompts first. Just before
closing the application, switch to the terminal, press Enter, then immediately
switch back and exit AutoCAD. The marker includes focus switching and any
later prompts. Leave the script running during a long shutdown. It never
issues a Close request. Wait for registry restoration. Press Enter at the
next-session prompt to restart or q and Enter to stop. A nonzero launcher
exit stops the batch. After a machine restart use the same command for a new
batch. If interrupted, follow the pending restore instruction before reuse.

Under CLIP_WORK each repeat.*/summary.txt contains the shareable timings.
Keep all individual acad.* logs private. marker_to_launcher_ms covers the
whole interval. When the leader can be identified, marker_to_leader_end_ms
and leader_end_to_launcher_ms separate the two parts to about one sample
(200 ms). Unknown or missing means no reliable endpoint. Without a marker,
only the session duration and unmarked tail are available. Leader CPU and
wait states cover up to the last 600 samples. A sleeping leader alone cannot
identify a blocking Wine call. Record the session index, test activity and
any visible wait or prompt, including a fast control for comparison.

### Five restarts and further desktop observations (d13a6ba)

All five repeat sessions exited 0 and restored the registry. In order,
marker to leader exit took 4606, 3005, 2804, 2803 and 2804 ms. Launcher
exit followed in 1201, 1200, 1201, 1402 and 1200 ms. Marker times include
switching back to the application. The earlier minute-long exit did not recur.

The lower Model/Layout and status strip sometimes shows Start content or
a second drawing grid. Opening another drawing can affect the first too.
A separate report during scaling describes an offset frame, white edges
and a missing strip after restore/maximize. The repeat mode did not log
geometry or input. Neither the cause nor the first affected build is known.

Use blank drawings only for the following checks. Key events are logged
locally. Do not enter private data or share the raw files. Only send
panel-summary.txt and observations. Registry restoration precedes analysis.

* Run `bash "$POPUP_TEST" handoff panel` at fixed 100% maximized.
  Tap and release left Shift once after each settled state without leaving
  the drawing. Use Start, first drawing, second drawing, first, second,
  Start, second. Record the strip at each mark. Close without saving.
  Repeat with the flash selector only if a baseline comparison is needed.
* Separate window test with the same panel command and just one drawing.
  Mark maximized, restored, resized and maximized again. Record any actual
  display scale changes separately. Do not mix resizing with tab changes.
* Delete was also reported before this trial. Check PICKFIRST without
  changing it. In a separate short `bash "$POPUP_TEST" handoff delete`
  run select an unlocked test line with grips in the drawing and press
  dedicated Delete once. Compare context menu Erase if it remains.
  The extra message channel can create large logs. Close without saving.

Stack entries use the last traced restack per root in bottom-to-top order.
R and U are mapped and unmapped remote containers, L local and O owned.
Only rectangles at least 600 by 300 are included. These are pre-crop
placements. Destinations summarize large reconfigurations on the root
since the previous mark, without a reliable child identity. The focused
root falls back to the largest known stacked window. Missing data is
inconclusive. Physical visibility is authoritative. Delete uses Linux key
111 and scan 0x153. Keypad decimal is counted separately. VK_DELETE counts
are queue observations, which can repeat. Translation may be skipped for
accelerators. Neither count proves that the application ran Erase.

### Tab, window and Delete evidence on d13a6ba

With the main window unchanged at 1920x1040 and scale 1, the front
drawing ended at y=1007. At marks 3 and 6 the rear local client started
at (6,218) and ended at (1914,1034) in the painter list. At 4 and 7 the
other rear client started at (91,303) and ended at (2011,1124). The
operator reported a broken Model/Layout strip on the second drawing and
partial recovery on the first. A 27-pixel overlap and an exposed 91-pixel
left margin would be consistent with the screenshots. These placements
are pre-crop. Confirm actual destinations and backend before attributing
the pixels. The clip candidate checks GL buffer size. Vulkan requests
format zero in win32u and skips the local GL path.

Resizing used dragging, moving and half-screen tiling. Scale stayed 1.
The root alternated between origins (0,0) and (-4,-4). At the final
marker the last configure said 1920x1040, while the interval contained
1567 destination requests for (0,186)-(960,1007). This is an interval
count, not the final width. Track root and child geometry separately.

Dedicated Delete generated one down/up pair with scan 0x153 and two
extended VK_DELETE queue records. Zero translations does not establish
a lost key. Accelerators may consume it before TranslateMessage. Check
PICKFIRST, selection grips and Erase independently.

Use `python3 -B "$POPUP_DIR/panel-detail.py" "$tabs" "$resize" "$delete"`
on the three saved directories. The filter associates a destination with
the preceding same-thread client update only across clip traces. It reports
the last such pair, which may predate the mark. Creation traces identify
the API. A missing pair is unknown. The last click recipient and Wayland
keyboard surface need not equal the Delete target. A following drop trace
may reflect filtering. No claim about final application delivery follows.

### Handoff d13a6ba, destination check at scale 1

At marks 3/6 and 4/7 the last paired rear drawing destination reached
1034, while the active drawing and remote GL stopped at 1007. In the
latter pair the rear destination started at x=91. These are destination
requests consistent with the partial panel, not proof of compositor
contents or of the intermediate parent bounds.

Separately, after resize at marks 2/5/6/7 a 1920x1040 visible window
reported a 1920x1078 client. The drawing reached 1045 or 1049 with a
four-pixel origin shift. The last half-width configure was followed by
1920x1040. Check nonclient geometry independently of child clipping.

Delete down and up reached distinct queue targets with extended scan
0x53. Neither matched the last click or keyboard surface. No associated
drop was seen. Check selection and focus before considering a key fix.

Use `bash "$POPUP_TEST" handoff backend` once with two blank drawings.
Tap left Shift at Start, first drawing, second drawing and back on first.
Keep the window maximized. Close promptly. Wine 11.23 logs Wayland Vulkan
creation on the vulkan channel, absent from panel mode. The extra trace
is large and restricted to acad.exe. Only share backend-summary.txt.
Counts indicate matching calls, not successful presentation. Compare the
separate vk-clip probe if the rear clients are Vulkan.

### Backend confirmation on the handoff trial

At scale 1 with the same 1920x1040 root throughout, the short backend
trace identified R3 as GL and L4/L5 as Vulkan. At marks 3, 5 and 7
the active L5 and R3 ended at 1007, while L4 ended at 1034. At marks
4 and 8 the rear L5 ended at 1001, unlike 1034 on the earlier run.
The 27-pixel excess is repeatable in one direction. Do not assume it
after every tab switch. Compare the [Vulkan probe](../winewayland-vulkan-child-clipping/README.md)
before changing clipping. The GL guard depends on a known attached buffer
size that the current Vulkan path does not provide.

The operator confirmed PICKFIRST=1 and successful Erase via the context
menu. Investigate focus and accelerator handling separately. The queue
trace does not show which handler consumed the key.

### Root frame after tiling (vkclip3)

The first 1920x1040 state had WS_THICKFRAME but no WS_MAXIMIZE.
At marks 2, 4, 6 and 7 a maximize command produced an outer 1928x1088
at (-4,-4), with a 1920x1078 client at (0,0). The next outer 1920x1040
kept that client, giving insets 4,4,-4,-42. Restore at 3 recovered zero
insets. The tiled 960x1040 at 5 had zero insets too. Move commands
were recorded but no size command. This does not identify a hit-test result.

Use `bash "$POPUP_TEST" vkclip3 frame` once with a blank drawing.
Mark the initial state, tiled left, after attempting a short drag on the
right edge of the tiled window, after maximizing and after restoring.
Use left Shift and let each state settle. Close without saving. The
local win and message traces can contain private text and be large.
Share only frame-summary.txt. The last six raw position requests and
changed WM_NCCALCSIZE geometry records per interval show whether
the oversized client was already present on return from the message.
Hit counts cover the entire interval, excluding DefWindowProc duplicates.
Missing hits are inconclusive. The separate count for other windows
does not identify the window under the edge. No runtime changes.

### Delete and close follow-up

The delkey check also enables local keyboard tracing. Use a disposable
blank drawing, no private text and only the test keys. Share summaries
only. delete-api.py counts calls on the observing thread for 750 ms
after a hardware Delete down observation. Repeated peeks extend that
window. Early API returns may have no result trace.

Run `python3 -B "$POPUP_DIR/reply-detail.py" SLOW_DIR FAST_DIR` on
existing metrics or delkey check logs. Type 7 is hardware and 6 is
posted. Counts represent observations, not distinct key presses.
The last frame trial SC_CLOSE starts the interval. Send and reply
records are paired by thread, destination, message and parameters.
Identical overlapping sends are ambiguous. A same-process receive
is a candidate only. No local match can also mean missing trace data
or transformed parameters. The elapsed time includes reentrant work
and does not establish a blocked receiver or a timeout.

Use `python3 -B "$POPUP_DIR/route-detail.py" SLOW_DIR FAST_DIR` with
existing checks. Hardware and posted queue lines are observations,
possibly repeated. A post call records intent, not successful delivery.
Window aliases are local to each report. Local spy counts cover only
the sending process up to the reply. Zero does not identify a remote
process. A 92171 ms WM_DESTROY send completed with status zero on
metrics while the fast delkey run had no long pair. The delay is
intermittent and cannot be attributed to the keyboard change.

The initial keyboard check used a function argument inside a function
called without arguments. Both the channel and report were skipped.
The launcher now retains the original package selector across calls.

### Sender and receiver evidence

On delkey 75d330e the first WM_DESTROY pair took 81517 ms in one
session and 15 or 10 ms in two others. The next pair took 12 to 14 ms.
Wine 11.23 win32u/message.c process_message emits the sender's spy
entry before send_inter_thread_message. A count of one local destroy
entry can therefore be entirely sender side.

Run `python3 -B "$POPUP_DIR/dispatch.py" SLOW_DIR FAST_DIR` on check
logs. Class hints use a fixed list and Wine's truncated fallback for
empty titles. They cannot establish process identity. The check traces
acad.exe only, so zero external observations are expected. Receiver
counts require a queue trace on a different thread with the matching
window and message during the send. Nearby key drops can be due to
message filters. Repeated queue observations do not count presses.

In the slow delkey run the hardware Delete and post call targeted the
same window, focus moved 4 ms later, and the posted key appeared in
the queue at 6 ms. No mapping or Unicode conversion for Delete was
observed on that thread in the observation interval. Check IME messages
and the posting thread before attributing the post to a component.

### WebView2 receipt timing

The first owners trial on 75d330e matched a WebView2 Chrome child
to the 101635 ms WM_DESTROY pair during a 103857 ms close. A second
unmapped pair took 22 ms. Both Windows and Wine showed a transition
from AFX to WPF and back. Only Windows erased the line. The observer
has no key timestamps, so the return may have followed Escape.

Use `FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" delkey receiver`
for the same work area. Prepare a blank drawing with one finished line.
During the 25 second watch, select the line, press Delete once and
leave the drawing alone until the watch ends. Do not press Escape.
Then close without saving. The same focus-only sequence can be run
with focus-owner-x86_64.exe on Windows. Local message traces may be
large and contain input. Share only terminal summaries.

Receiver mode enables the msg channel for AutoCAD and WebView2.
Only a unique MSG_OTHER_PROCESS observation from another process for
the matching WM_DESTROY target within a send/reply interval splits
the interval. Pickup-to-reply includes scheduling and sender work.
A missing receive does not establish that the receiver was blocked.

The receiver trial on 75d330e took 89584 ms to destroy the root. The
WebView2 child received WM_DESTROY after 1 ms and the sender retrieved
the reply 87337 ms later. Both targets had 38 receiver events. Use
`python3 -B "$POPUP_DIR/receiver.py" LOG_DIR` to compare events around
the largest gap. The last boundary may be sender reply retrieval.
Counts cover only enabled trace channels and cannot identify the
function that blocked.

Without Escape the observer saw AFX followed by WPF at 4466 ms and
no further transition through the end of the watch. Typing ERASE on
a preselected line worked. Run `python3 -B "$POPUP_DIR/shortcut.py" DRIVE_C`
to count literal Delete and Erase hints within accelerator entries in
standard profile and factory acad.cuix copies. The check is read-only.
It cannot determine the active menu, resolve indirect macros or exclude
built-in bindings. Zero matches are inconclusive.

### Separating receiver work from reply latency

Run `FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" phase receiver`
for the measured 1920 by 1040 work area. This pins trial 50811892887
(5e920dd) with the delkey stack plus a trace-only win32u patch. Use a
blank drawing, select one line, press Delete once, wait without Esc until
the watch ends and close without saving. Keep the logs and owners.local
private. Only share the summaries.

The first 24 Delete records per measured process include peeks (remove=0),
WH_KEYBOARD entry and acceptance, post calls, and equality bits after
WH_GETMESSAGE for hardware and posted keys. Times and thread equality
refer to the first record. A post call alone does not establish delivery.
The shortcut scan compares serialized accelerator elements when both
single copies parse without skips. Token and numeric counts are hints,
including modifiers or unrelated attributes. Built-in bindings may live
outside those elements.

For a unique cross-process WM_DESTROY pickup, from_pickup_ms records
entry and return of the window procedure, submission and return of the
server reply call, and the sender leaving its wait. An early reply can
precede procedure return. A question mark means no matching trace.
The previous 87,329 ms gap ended at sender retrieval, so that trace alone
cannot assign the delay to WebView2, the server or sender wakeup.

### Built-in IME comparison and WebView2 waits

On the phase run acad.4oimEE, the keyboard hook accepted Delete.
The hardware Delete marker after WH_GETMESSAGE was missing. A post
followed at +1 ms and the posted message survived WH_GETMESSAGE unchanged
at +13 ms. Wine 11.23 can replace the key with VK_PROCESSKEY after
WH_KEYBOARD. The built-in IME can then repost a key when the driver
returns STATUS_NOT_IMPLEMENTED. The phase trace alone cannot confirm
that path. The profile and factory accelerator XML matched.

With the same work area, repeat the receiver steps with a blank drawing
and no private text. Both modes enable extra local logging and can use
significant disk space. Close without saving before starting another run.

    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" phase receiver
    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" ime receiver

Trial 50823553988 (b349110) adds a debug-only imm32 change to phase.
For the built-in e001 layout and a readable idle composition state,
Delete can pass to the application directly. Check for direct=1, the
hardware stage and actual erasure. The synthetic layout is not unique
to Wayland. This experiment does not establish a general IME policy.

In acad.4oimEE the remote WM_DESTROY procedure returned after 101161 ms.
The reply and sender wakeup occurred in the same recorded millisecond.
The new summary pairs single and multiple object waits on the receiver
thread during the send. It excludes other threads and does not cover
all blocking APIs. Keep logs local and share only terminal summaries.

### Destroy receiver peer activity

In the two comparison runs the WebView2 receiver entered an infinite
NtWaitForSingleObject at pickup +50 and +49 ms. Both waits returned
success after 84143 and 97205 ms respectively. The one timeout counted
in each run belonged to a different wait. Do not shorten WM_DESTROY
or skip the reply based on these timings.

Run `python3 -B "$POPUP_DIR/receiver.py" FIRST_LOG_DIR SECOND_LOG_DIR`
on the existing sync traces. For the longest receiver wait of at least
100 ms on a single object the report counts signal calls from other
threads of that process with the same handle during the wait. It
summarizes the last three candidates and their completed waits within
the interval. This is a correlation only. Trace entries precede the
actual signal operation, handles can be duplicated or reused, and
thread or process exit can wake a waiter without a logged signal.

### Signal thread history

Both slow traces showed a single NtSetEvent on the same handle from
another thread in the receiver process in the millisecond of return.
The 18 and 20 timeouts were process peer totals. Neither signal thread
had a paired wait starting and finishing within the receiver interval.

Run `python3 -B "$POPUP_DIR/signal-history.py" FIRST_LOG_DIR SECOND_LOG_DIR`
on the saved phase and ime logs. A second streaming pass follows the
signal thread before the receiver wait and up to the matching call.
A negative start_vs_receiver_ms means the matched wait began earlier.
The quiet interval is clipped to the receiver wait and measures trace
silence only. A function trace can record entry without recording return.
No unique signal or missing ownership means no attribution.

### Completion port timings

The 84143 and 97205 ms receiver waits included signal-thread trace
gaps of 52154 and 65217 ms after NtRemoveIoCompletion. This leaves
31989 and 31988 ms outside the longest gap. Those remainders can
include multiple waits. The old entry trace has no return timestamp.

Replaying signal-history.py also prints gaps of at least 500 ms
(up to the ten longest) and distinguishes address waits from wakes.
Zero port pairs on an older build means no instrumentation.

    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" port receiver

Trial 50837325512 (ab092a4) keeps the ime stack and brackets the
blocking server wait inside NtRemoveIoCompletion. Use the same blank
drawing and receiver steps. Share only the summary. A negative port
start precedes the receiver wait. The duration covers the full call
to server_wait_for_object and overlap_ms counts only time inside
the observation interval. Relative timeouts use whole milliseconds.
Absolute deadlines and infinite waits have separate labels. Status
0x102 indicates a timeout. The trace omits immediate dequeues and
zero timeout polls. No release patch or timeout changed.

### Explicit completion posts in the fast and slow runs

The port trial had a 67 ms receiver wait in the fast run. In the slow
run, seven server waits overlapped 92561 of 92568 ms. Two timed out
after 2554 and 20930 ms. The final one started at +31988 ms and woke
successfully after 60579 ms with a requested 198698 ms. The two older
traces also had a gap beginning at +31988 ms. Only the port trial has
paired server timestamps.

Run `python3 -B "$POPUP_DIR/port-history.py" FAST_LOG_DIR SLOW_LOG_DIR`.
This includes short receiver waits and the final twelve paired server
waits before the signal. P numbers are local to each observation.
The three post columns distinguish the destroy receiver, the signaling
thread and other threads in that process. Post age is relative to each
wait return and may include a post before the receiver blocked.
Other removes count calls, while returns_ok counts successful traced
server waits on other threads. A peer can enter before the interval.

These are call entries and wait statuses. A successful wait does not
identify a packet. A post may fail or another consumer may take the
packet. The same-handle comparison misses duplicates and server-side
I/O completions. A missing explicit post alone cannot establish a lost
wake. No port handles, completion keys or payloads are printed.

### Packet origin trial

The fast and slow runs each recorded 17 remove calls and no explicit
same-handle posts during the receiver wait. In both runs the last
matching UI post preceded the wait by about 13 ms. This leaves async
I/O, job notifications and other sources unresolved.

    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" packet receiver

Use the same blank drawing steps and capture one fast and one slow
close if possible. Keep raw logs private. Trial 50864182529 (be91a7c)
adds a paired debug server and ntdll to the port trial. The local
summary uses only the WebView2 signal thread and shows up to 32
successful dequeues. A dash in waited_ms indicates no paired server
wait. The packet code is distinct from the wait result. Queue time
runs from enqueue to server reply preparation, including any delay
after assignment to a waiter. Async I/O age runs from creation of the
server async object to enqueue. Both are sampled in server monotonic
milliseconds. Neither measures time spent in the application callback.
A missing source should be treated as inconclusive.

The debug client requests three additional unsigned integers via
optional reply data only with sync tracing enabled. The server labels
posts, job messages, direct fd completions and async completions and
distinguishes the two named pipe endpoints. Use only the paired trial.
No change to the release series.

### Broken pipe timing

In the first slow packet run the receiver waited 87944 ms. Its signaling
thread dequeued an async server pipe completion with STATUS_PIPE_BROKEN
in the signal millisecond. Its server I/O age was 87939 ms with 0 ms
queue residence. Another broken pipe preceded the wait by 3 ms.
This does not identify the client or establish that a disconnection
is itself abnormal during shutdown.

Run `python3 -B "$POPUP_DIR/pipe-history.py" SLOW_LOG_DIR FAST_LOG_DIR`
on saved packet traces. Process labels are local to each run. Counts
of pipe packets and last sync timestamps cover the interval starting
250 ms before the receiver wait through trace end. Broken packet
details stop 250 ms after the signal. Near counts include both sides
of the signal. A last trace is not proof of process exit, and nearby
client and server packets need not refer to the same pipe.

### Opposite pipe creator trial

In the packet trace the slow WebView2 receiver waited 87,944 ms. A server
pipe I/O completed with STATUS_PIPE_BROKEN after 87,939 ms with no measured
queue delay. Three server completions coincided with the signal. One process
last emitted sync activity 14 ms earlier. The fast trace also had a broken
server pipe, then a successful completion at the signal after a 6 ms wait.
The two root close commands were 7,224 ms apart. Receiver timing starts at
the last close. A broken pipe alone cannot distinguish the two paths.

Use the same work area and blank drawing procedure as packet. Run
`FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" peer receiver` for the
1920 by 1040 setup. Tap Delete once on the selected test line, wait until
the watch ends, then close once and discard changes. Share only the summary.
To reprocess locally use `python3 -B "$POPUP_DIR/pipe-history.py" --full DIR`.

The peer debug build tags the opposite creator when the async request is
created on a connected pipe. A duplicated handle can have a different last
holder. Process labels are local to each timeline. Roles are switch hints.
Shutdown marks entry into loader shutdown, which may be absent on forced
termination. Neither the last sync event nor the shutdown marker proves
exit. Unknown data including missing tags in earlier builds appears as
`?`. Signal packet times are relative to the matching event signal.

### WebView2 GPU control

One peer run took 87,782 ms from a single close to root destruction.
WebView2 waited 85,599 ms. The GPU process last logged sync activity
15 ms before the signal. Three server pipes broke 2 ms before it. All
three reported the receiver as opposite creator. The final holder is
unknown. Check the existing trace with `python3 -B "$POPUP_DIR/pipe-history.py" DIR`.

Compare `peer receiver` and `peer receiver-cpu` on the same build and
work rectangle. The control appends only `--disable-gpu` to the WebView2
arguments for this launch. Check that Start renders before proceeding.
Keep the drawing and close procedure identical. Alternate runs because
fast exits also occur with the default arguments. The flag is a request.
Chromium may still start GPU processes for software rendering. Loaded
modules alone do not prove which backend rendered frames. GPU role
timestamps are relative to the receiver signal. Thread counts and last
activity cover only sync traces during the receiver wait.

### Paired GPU WebView2 trial from PR 14

With the peer build and --disable-gpu, root destruction took 2340,
2058 and 2133 ms and the WebView2 destroy replies took 46, 46 and 44 ms.
Start stayed gray in all three runs. This control is not a usable fix.
The slow accelerated sample took 87782 ms and included an 85599 ms wait.
The difference can also reflect the missing content.

Run 50886367636 keeps the 24 peer patches and adds krokosik's targeted
remote GL path from 8b2084b to both builds. Only finish adds 9deb677
(glFinish before queuing the image). Both request ANGLE GL with GPU
enabled and temporarily set the WebView2 EmulateModeset override to n.
This changes two variables relative to peer. Compare remote with finish
to isolate the barrier. No changes to the normal series.

    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" remote receiver
    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" finish receiver

Use the measured work rectangle. Before starting the watch check Start
content, hover and restore/maximize, then use the same blank drawing
procedure for both. Close once after the watch and discard changes.
Alternate runs, checking the summary and registry restoration each time.
Reject blank Start even with quick exits. Share only summaries.

The presenter candidate a999394 needs a separate integration. Its
WM_WINE_SWAPCHAIN_INVALIDATE lParam carries time where the existing
remote ordering patch uses order_only. Preserve both semantics and
target the real root for refresh and handoff before testing it. Its
current-surface dependency overlaps our existing surface selection.
PR 14 reports Inventor rendering and latency results, not an AutoCAD
shutdown fix. X11 and cross-app checks remain open.

### Presenter and GPU slot waits

Start rendered in both GPU trials. Remote took 85,311 ms to destroy the
root, including a WebView2 destroy reply after 82,763 ms. Finish took
93,386 ms and 91,088 ms respectively. The busy GPU process last logged
sync activity 28 and 16 ms before the signal. Its role marker was about
162 s before the signal in each run. This timing alone cannot establish
a timeout or prove that a frame was blocked.

Run 50896831913 keeps the finish stack for both arms. Slots traces a
producer waiting for an available swapchain image. Presenter also adapts
krokosik's a999394 from PR 14. It moves presentation to a message-only
window, keeps the low bit of the invalidation timestamp for order-only
changes and refreshes the actual root via the existing Wayland callback.
It uses our present-time surface selection instead of stacking another
surface selector. This is a debug integration, including shared user32
and WOW64 callback changes. It is not a release patch. Cross-architecture
messages, lifetime, X11 and Inventor still need review and testing.

    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" slots receiver
    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" presenter receiver

Keep startup-to-close time comparable. Check the same Start content and
hover, then use the same blank drawing, Delete and single close sequence.
The presenter ready and create counters refer to startup and creation
attempts, not successful presentation. Slot overlaps count observed GPU
waits from the last close through root destruction. A pending interval
may reflect a process that exited without logging a return. Zero observed
waits cannot exclude blocking before acquisition or in other GPU calls.

### Dimension preview without MEASURE

Two further presenter sessions reportedly closed quickly. The second
session ended before the watch was armed. Its exit has no watch timing.
The interactive issue was intermittent cursor lag near geometry during
dimensioning. Compare the same drawing, snap settings, zoom, layout
and pointer path with the same launcher and no running watcher.

    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" presenter normal
    FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" clean normal 3

Use the actual primary work rectangle at 96 DPI. Both commands keep the
WebView2 GL, presenter, work rectangle and temporary registry settings.
Normal mode requests WINEDEBUG=-all and disables DXVK and VKD3D logging.
No MEASURE binary is downloaded or started. There is no keyboard trace,
timing helper, watch interval or terminal prompt. The launcher output and
exit status remain local. The optional last argument is a session count
from 1 to 20, default 1. Close normally to advance. A launcher failure
or failed restoration stops the batch.

The clean package also omits the diagnostic patches listed in
patches/candidates/wayland-presenter-clean/README.md. Compare motion
over empty space, over a line and at an endpoint before placing the
dimension. Test on a copy. Report responsiveness and whether exit was
quick. A quick exit without instrumentation is a qualitative observation.

### DIM hover comparison on the clean runtime

Use `FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" clean dim` for that
work area. This single session enables local key and Wayland traces for
acad.exe. Use only a blank drawing and test commands. Logs can be large
and contain sensitive input. Share only dim-summary.txt.

Record original settings. Keep DYNMODE at 3 and DYNPIVIS constant. Draw a
line. With DYNPROMPT 0, start DIM and hover the line without clicking.
Tap left Shift, move continuously across the line for six seconds, tap
left Shift again, then Esc. Repeat with DYNPROMPT 1 at the same speed.
Restore settings and close without saving. Avoid other left Shift presses.
Pair labels reflect order only. Check that the perceived difference persists.

Motion gaps measure driver trace cadence, not display latency. Small means
positive dimensions up to 800 by 160 pixels, a heuristic that can include
unrelated windows. Changes exclude the first rectangle per window per pair.
Small SHM counts buffer attachment traces across the process. Compare similar
durations and motion rates. Reprocess with `python3 -B "$POPUP_DIR/dim.py" "$logdir"`.

For extra Shift presses, run
`python3 -B "$POPUP_DIR/dim.py" --intervals "$logdir"` to show every
adjacent interval. Esc and other key-down counts help identify setup
intervals. Confirm marker order before assigning settings. A dash for
motion means no samples were observed. Logs from 05abe4b lack the cursor
channel and only support window and buffer analysis. SHM rates count
attachments per second, not displayed frames.

Use `python3 -B "$POPUP_DIR/dim.py" --activity "$logdir"` on logs from
79d218e or later to compare complete 50 ms bins. A bin is active if it
contains at least three pointer samples spanning at least five screen
pixels on either axis. The first line counts active bins without a small
window rectangle change, without a small SHM attachment, and without either.
These are process-wide counts. Compare fractions of active bins across pairs.

The next lines rank up to five small windows by changed rectangle count.
IDs are local to the log and assume no handle reuse. Common size is the
most frequent size at a change. Per-window no_change counts active bins
without a change for that handle, including times when it might be hidden.
quiet_thread is the subset with no cursor or waylanddrv trace on the
thread that reported the most changes for that handle. Silence does not
prove blocking. Neither bin counts nor attachments measure displayed FPS.

The activity report also compares top-left changes for each ranked handle
across all sizes. The win stage observes WAYLAND_WindowPosChanged and the
sub stage observes wayland_surface_reconfigure_subsurface just before
wl_subsurface_set_position. Each stage ignores its first observation and
duplicate positions. sub_calls includes all observed calls in the pair.
active_moves and the both/only counts use active bins only. A move can
cross a bin boundary, and a child or toplevel may have no sub trace.
Do not equate missing matches with dropped frames. Moving an owned
subsurface can commit the parent while reusing an existing child buffer.

For a local WM_MOUSEMOVE comparison use
`DIM_MESSAGES=1 FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" clean dim`.
This adds acad.exe message tracing to the same two pairs. The log can
be large, expose private input and affect timing. Use one blank drawing
and share only the summary. Compare the two pairs within this run.

The activity report counts completed dispatched WM_MOUSEMOVE callbacks.
Each pair ranks up to three thread/window combinations by callback count.
Ranks can change between pairs. Handler spans include nested calls and
tracing overhead. Between spans measure the previous return to the next
entry for that target, including idle time and other work. Sent messages
are tracked separately, and DefWindowProc is excluded. No one-to-one
mapping to pointer samples is assumed. Missing spy events or unmatched
calls limit interpretation. These timings do not measure display latency.

Run `python3 -B "$POPUP_DIR/dim-gaps.py" "$logdir"` on an existing
DIM_MESSAGES=1 log. Per pair the busiest dispatched WM_MOUSEMOVE target
defines gaps from callback return to the next dispatch. For gaps of at
least 40 ms, with_motion requires three or more process pointer samples
spanning at least half the gap. This heuristic discounts pauses and
does not require continuous input. Only qualifying gaps contribute to
the timing distributions and top three examples.

innermost_ms assigns each millisecond once to the innermost observed
message on that thread, excluding DefWindowProc. outside includes
unobserved work and messages already open at the gap boundary. Events
at the exact boundary timestamps are excluded. entries counts message
starts. quiet_edges counts the boundaries of the longest trace silence
per gap. in/out labels use hexadecimal message IDs. Silence is relative
to the selected trace channels and does not establish a wait or its cause.

Use `python3 -B "$POPUP_DIR/dim-text.py" "$logdir"` on the same saved
DIM_MESSAGES=1 trace. Each pair covers the entire marked interval on the
busiest mouse dispatch thread, including short gaps. Up to six anonymous
targets are ranked by summed inclusive WM_SETTEXT duration. Nested calls
can overlap. self counts sends marked "from self". followed_by_getline
counts completed sets followed by EM_GETLINE on that thread and handle
before another set, allowing unrelated intervening events. Neither message
identifies the text content. Class families and edit styles are hints from
creation records. A missing record yields ?. Sizes are the most frequently
observed window sizes during that pair. IDs assume no handle reuse.

For dim-text.py, created is the creation size and last_client is the last
WM_SIZE observed up to the closing marker, including pre-marker history.
auto_hscroll reflects the creation style. These hints do not determine
the formatting rectangle. See ../user32-edit-wrap for the isolated probe.

For targets with EM_GETLINE, dim-text.py groups WM_SETTEXT spans below
16 ms and at least 16 ms. For each completed set it counts subsequent
line reads until the next set on that thread and handle or the marker.
Statistics are median, p95 and maximum. read_units sums successful line
read return counts per set with observed returns. Repeated indices and
truncation can make this differ from the original text length. The
formatting message counters cover the whole marked interval only.

### Isolated EDIT timing

Trial 51046677634 recorded zero qualifying user32 samples in AutoCAD.
This leaves the active implementation and the time spent in it unknown.
Trial 51059164246 instruments both user32 and comctl32_v6. First run
`bash "$POPUP_BASE" editcost edit-long` as a positive control in a
disposable prefix. Both architectures must produce numeric samples.
The synthetic workload does not establish which DLL AutoCAD uses.

Run `FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" editcost dim`
with the actual work area. Use a single blank drawing, DYNMODE 3,
DYNPROMPT 1 and hover a line in DIM for ten seconds. Close without
saving. No key markers. Share only edit-summary.txt. The separate
diagnostic runtime adds edit-cost.patch and edit-v6-cost.patch to the clean trial stack.

The editcost (user32) and editv6 (comctl32_v6) channels measure nonempty
multiline non-password sets throughout the session, including startup.
Each channel marks first entry even for other sets. trace_counts includes
these markers, DLL load log matches and unparsed channel lines. The v6
NotifyWinEvent timing is reported separately after total.
The counters contain no text. Groups are ranked by total cost.
All times are microseconds. total starts after optional ANSI conversion
and counting. replace ends after replacement. layout covers line
rebuilding including region creation. setup and analyse accumulate DC
setup and ScriptStringAnalyse times during the set. calls and units
count analyses and input units across them. Timing fields overlap.
The probe cannot identify time spent outside Wine's EDIT implementation.

Trial 51059164246 captured 510 user32 sets on each edit-long architecture.
AutoCAD used v6 exclusively for the captured sets. All 268 instances of
the seven-line 557-unit group exceeded 16 ms. Median total 40728 us,
23 analyses over 3490 units and 40295 us inside ScriptStringAnalyse.
The separate notification peaked at 5 us across 5131 samples.

Trial 51069290907 adds shape-cost.patch. Use the same commands above.
The summary now requires both EDIT and shaping samples. It ranks successful
non-password SSA_TAB glyph analyses of at least 32 UTF-16 units by total
time across the session. These include startup and may include other
callers. ctrl counts ASCII controls, run is the longest identical-unit
sequence. Font height and weight are logical values. Times in microseconds
cover ScriptItemize, fallback checks, fallback handling including font
selection, ScriptShape and ScriptPlace. Other includes allocations and
layout. Logging overhead affects the enclosing EDIT timer. No text or
font names are emitted by the probe.

### Revit 2027 temporary GPU trial

From a Wayland terminal with CLIP_WORK and POPUP_DIR set, close all
applications using the prefix. Run
`bash "$POPUP_DIR/revit-gpu.sh" /path/to/revit-prefix` with the experimental
Revit launcher installed in `~/inventor-on-linux`. This uses the rect runtime
and the 1920x1040 work area from the AutoCAD test. The launcher can run
normal prefix migrations. Use a disposable prefix for full isolation.

The test compares x64 libraries against verified DXVK 2.7.1 and
vkd3d-proton 3.0.1-winum-1. It temporarily adds missing matches beside
Revit.exe and refuses to replace conflicting application files. The
native-first override applies to this launcher session. The normal Revit
profile disables these packages because D3D11 class linkage and WARP
can fail. A native DLL load alone does not demonstrate device creation.
Check Revit's DXVK log and the 3D view. D3D12 can remain unused.

After an interruption, close the prefix and repeat the command with
`--restore` appended. Only trial hard links still matching the staged files
are removed from the application directory. Keep logs local.

Use `python3 -B "$POPUP_DIR/revit-summary.py" "$CLIP_WORK"` before a new
launch to inspect the newest Revit launcher log, or pass its run directory.
The launcher prints the Revit process exit code and can itself return zero
after a failed start. Module loads and keyword counts are diagnostic hints.
The vkd3d log covers the session, including helper processes.

For a control run append `--builtin` to the launch command. This keeps the
rect runtime and Wayland, forces Wine's DXGI and D3D libraries for the
session and skips GPU package staging. Both modes include Wine errors.

Both launch modes **persistently set** HKCU\Software\Wine\Drivers Graphics
to wayland in the supplied Revit prefix. They verify the value and wait
for the old Wine session to end before launching. The --restore option
only cleans up temporary libraries. A prefix restricted to x11 could
previously fail to create windows when DISPLAY was unset. Check the
winediag function counts in the old run before assigning a cause.
