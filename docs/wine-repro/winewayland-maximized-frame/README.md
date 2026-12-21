# Maximized frame and work area

The native KDE Wayland frame trace on f660d13 recorded a 1920x1040
configure. At mark 5 the outer window shrank from 1928x1088 to 1920x1040
at (-4,-4). The client returned by WM_NCCALCSIZE remained (0,0)-(1920,1078).
At mark 7 a direct transition from 1149x1040 produced the same client.
Restore at 6 and 8 returned to matching rectangles. At mark 3 the tiled
width changed from 960 to 1149 without a logged SC_SIZE. This is compatible
with compositor resizing. The trace cannot establish untiled edge behavior.

Wine 11.23 dlls/winewayland.drv/display.c initializes rc_work from
rc_monitor. In dlls/win32u/window.c get_maximized_rect may use rcWork,
and calc_ncsize accepts the returned client. Check the actual API
values before choosing a fix. Neither a taskbar height nor a frame
thickness can be inferred from the client overrun alone.

## Measurement

[Bundle 50677423168](https://github.com/Harvi654/winum/actions/runs/50677423168)
uses the same two executables on both systems. Keep a visible desktop
panel with auto-hide off. Use one monitor at 100% where possible.

* Run `bash "$POPUP_BASE" vkclip3 max-frame` on KDE. The script downloads
  and checks the bundle and runs both programs in a disposable prefix.
* Copy the clean bundle to offline Windows 10 and run run-measure.bat.
  Return both result-max-frame files and exitcodes.txt. The bundle-only
  command is `bash "$POPUP_BASE" bundle max-frame`.

Each case shows, maximizes, restores, changes normal size and maximizes
again. Standard uses DefWindowProc. Work-client deliberately sets the
maximized client to the monitor work area. It models one possible
application policy and makes no claim about AutoCAD internals.
All boxes are screen edges. SPI_GETWORKAREA describes the primary monitor.
The last NCCALCSIZE pair per interval can precede a later reposition.
Positive overflow means the client extends past the outer right or bottom
edge. Compare client to work and monitor as well. A window with a normal
frame may legitimately extend beyond the work area. Completion and exit
zero mean the measurement ran, without asserting a particular geometry.

## Desktop results and diagnostic control

Both Windows files from 8d4ce50 were byte-identical, with exit 0.
The native KDE f660d13 runs also exited 0 on both architectures,
without X11 loads or protocol matches. Both maximizations agreed.

| Measurement (screen edges) | Windows 10 | Wine on KDE |
| --- | --- | --- |
| Monitor | 0,0,1920,1080 | 0,0,1920,1080 |
| rcWork and primary SPI work area | 0,0,1920,1040 | 0,0,1920,1080 |
| Outer window | -8,-8,1928,1048 | -4,-4,1916,1036 |
| Standard client | 0,23,1920,1040 | 0,26,1912,1032 |
| Work-client | 0,0,1920,1040 | 0,0,1920,1080 |

The custom probe overflows by 4 and 44 pixels, compared with 4 and
42 in the CAD trace. It demonstrates a mechanism, without identifying
the application's source of geometry. Correcting work height alone may
leave a four-pixel overrun on both axes at the same outer position.

[Desktop diagnostic 50677980728](https://github.com/Harvi654/winum/actions/runs/50677980728)
uses 32db64f on the same release base 144ea4e5aedb584794ced4f9b818ab5baf76158a.
It adds an opt-in process-local change to monitor_get_info for the
measured primary display only. It cannot discover panel position and
must never be shipped. No display settings are written. Use the same
bottom panel and scale, with no other sessions running.

```bash
bash "$POPUP_BASE" workarea max-frame && bash "$POPUP_TEST" workarea frame
```

The first command requires the measured work area on both architectures.
For CAD mark one blank drawing at initial size, tiled left, maximized,
restored, then maximized again. Check lower and right edges. No need
to drag. The workarea mode omits the message spy, so ignore hit counts.
Share only summaries. Compare the returned client and the actual panel
before considering any runtime fix.

## Frame control after the work-area experiment

On 32db64f both architectures passed the work-area check. The custom
probe overflow fell from 4,44 to 4,4. AutoCAD's maximized client height
fell from 1078 to 1038. The maintainer reported the bottom recovered
after tiling and maximizing. A white strip remained above and left.
At marks 2, 6, 8 and 10 the button path first created an outer 1928x1048
at (-4,-4), then resized it to 1920x1040 at the same origin. The client
began at (0,0). At mark 4 the move path placed both origins at (0,0).
There is no per-mark visual confirmation. Free edge resizing remains open.

[Trial 50684088600](https://github.com/Harvi654/winum/actions/runs/50684088600)
at 77d1438 keeps the same debug work area. For matching maximized
configures it preserves a symmetric outer frame to test existing xdg
geometry handling, otherwise it aligns the window with the work area.
Neither debug patch belongs in a release. The compiled predicate test
takes the patched winewayland.drv/window.c as its only argument.
It checks geometry decisions only. Check actual composition on KDE.

```bash
bash "$POPUP_BASE" keepframe max-frame && bash "$POPUP_TEST" keepframe frame
```

Use a blank drawing. Mark the button maximize, restore to a floating
window, try dragging the free right edge and mark again, tile left,
then maximize by button. Tap left Shift after each step. If restore
fills the desktop, report that there was no free edge. Inspect the
white strips, lower panel and pointer alignment. Keep the large local
message trace private. Only share the printed summary. Geometry is
the last traced xdg request, not a pixel measurement. Edge counts
span the interval. Zero can also mean no traced hit test.

## Keep-frame desktop result

Both architectures completed eight samples on 77d1438 with exit 0 and
no protocol matches. The standard client ended at (1920,1040) and the
work-client filled (0,0)-(1920,1040). Both had four pixels of outer
frame on the right and bottom. On the recorded CAD run, marks 1, 3,
5, 7 and 10 kept the frame. The xdg geometry started at (4,4) and
measured 1920x1040. The white top and left edges disappeared. The CAD
client ended at y=1038, two pixels short of the work area. A thin bottom
strip appeared intermittently. There is no synchronized pixel sample.
Do not infer a constant padding adjustment from this observation.

The maintainer still could not resize at the edge and reported two
slow exits. One frame summary was supplied. At marks 8 and 9 the root
was restored at 960x1040. No size command was recorded. Use
`python3 -B "$POPUP_DIR/edges.py" "$CLIP_WORK/acad.W9OhRA"` on the saved
trace. Right motion counts cover the last eight pixels of a nonmaximized
root excluding 32 pixels at each end. Press uses the last known motion.
Hit and cursor counts cover whole intervals and cannot associate an
individual press with its handler. Missing events are inconclusive.
Exit timing uses the last observed root WM_CLOSE, destruction and last
trace event. It does not measure launcher exit or establish a cause.

### Follow-up on the 15-mark trace

The original keepframe launcher omitted the cursor channel used by
wayland_pointer.c. Disregard the zero right_motion/press counters.
No SC_SIZE was seen. Intervals 11 to 13 ended maximized and included
40 root edge returns. The state at the mark does not establish the
state at those returns. The recorded WM_CLOSE preceded root destruction
by 84740 ms, with 1079 ms of subsequent trace. This is one slow sample.

Run `python3 -B "$POPUP_DIR/frame-events.py" "$CLIP_WORK/acad.W9OhRA"`
on the existing trace. The filter pairs WM_NCHITTEST by thread and
target. It uses signed screen coordinates and the largest tracked
toplevel in that process at entry. Right counts exclude maximized
states and corners. Other windows may include unrelated popups.
Cursor click and nonclient down counts cover the full interval.
Only restored marks or intervals with relevant events are printed.
Silence on the WM_CLOSE thread can also mean untraced activity.
No raw titles, text, handles or point coordinates are needed.

In the saved 15-mark trace, interval 9 had 224 right-band returns,
all HTCLIENT on other HWNDs. The 40 root resize hits were all during
maximized states. Five gaps of at least 500 ms accounted for 83624 ms
of the 84740 ms WM_CLOSE interval. The longest began at +4732 ms
and lasted 68914 ms. Silence alone does not establish a wait cause.

Use `frame-events.py --detail` with that same directory to group right
hits by distance from the right edge and anonymous target. Child depth
uses creation-time parent links and observed styles, so later reparenting
can invalidate it. Other events are counts from other threads of the
same process during each gap. Open message numbers are inferred from
matched trace nesting since WM_CLOSE. Function labels bracket a gap
and do not identify a blocking call by themselves.

## Right-edge routing and shutdown observations

Interval 9 in the saved keepframe trace had 122 hits at distances 1–2,
40 at 3–4 and 62 at 5–8 pixels from the right edge. All 224 returned
HTCLIENT, from two inferred depth-three children (164 and 60). No
restored root sizing hit was recorded. Do not force all child hits
to the parent. Controls at a window edge need normal input too.

The five shutdown gaps were inside the inferred WM_CLOSE, WM_CLOSE,
WM_DESTROY nesting. During the 68914 ms gap, other threads logged
94470 events including 46794 message entries and as many exits.
Wine 11.23 win32u/input.c traces process_wine_clipcursor at entry.
Two such records surrounding a gap do not time the function. Identifying
a wait would require more evidence from the closing thread.

### Restored window control

[MEASURE 50691266255](https://github.com/Harvi654/winum/actions/runs/50691266255)
at 1c6e351 runs without CAD. Use the existing keepframe package:

```bash
bash "$POPUP_BASE" keepframe edge-hit
```

On Windows use the same verified bundle in a fresh directory with
run-measure.bat. Keep the window unobstructed and leave it alone on both
systems. The test samples WindowFromPoint at seven physical distances
from the right edge of a restored window, then sends a separate direct
WM_NCHITTEST to the root. All windows are on the same thread.
The columns at each point are target depth (0 root, 3 deepest, -1
unknown), direct root hit (1 client, 11 right) and a hexadecimal mask
of callbacks during WindowFromPoint (bit 0 root through bit 3 deepest).
The mask excludes the direct message. A -1 target is inconclusive.

Standard and standard-again use normal framing. Full removes the
nonclient inset. Root-edge adds an explicit eight-pixel right hit only
to the root. Pass additionally returns HTTRANSPARENT in all children.
The last two are controls for routing. They are not descriptions of the
application's code. This measures selection and default frame metrics,
not physical dragging, capture, or compositor resize requests.

### Right-edge results and metric control

The Windows 10 and 11 x86_64 and i686 reports were byte-identical.
Both standard phases reported an 8 px frame and inset, padded 0.
The keepframe trial at 77d1438 reported 4 px and padded 0 on both
architectures. Only distances 5 and 8 changed targets in those phases.
Full, root-edge and pass agreed at all seven distances. A direct
HTRIGHT from the root did not override the deepest child in root-edge.

Run the same probe at 96 DPI with a fresh disposable prefix:

```bash
bash "$POPUP_BASE" keepframe edge8
python3 -B "$POPUP_DIR/frame-events.py" --borders "$CLIP_WORK/acad.W9OhRA"
```

Wine 11.23 adds a 3 px dialog frame to BorderWidth. The control sets
BorderWidth to 5 positive pixels only in the probe prefix and restarts
its server. Expect win10_win11_match=1 twice for exact agreement.
This cannot establish that a frameless application will resize.

The independent trace summary finds same-process rectangles up to 32 px
wide or tall within 16 px of an edge covering at least half its length.
L/R/T/B intervals are relative to the edge, positive outwards. Roles
are last observed top, sub or unknown. At most eight are printed per mark.
Positions can be stale or hidden. Presence does not establish input
delivery and absence does not rule out other resize mechanisms.

### Application check with the same metric

On keepframe 77d1438, edge8 matched all five phases on both architectures
with no protocol matches. The old application trace showed a single
32-pixel horizontal strip at all 15 marks and no narrow right-side
candidate. The restored right-edge hits still need an application check.

With the application closed, use the same 1920x1040 work area at 100%.

```bash
bash "$POPUP_TEST" keepframe frame8
```

This changes the existing acad-wl prefix during the trial. It requires
a numeric REG_SZ BorderWidth, saves it in the local recovery script,
sets 5, waits for the server to exit, then uses the frame trace.
After the launcher exits it restores and reads back the original value.
Do not start other sessions on this prefix during the trial. If interrupted
with recovery pending, close the application and run
`bash "$CLIP_WORK/restore-registry.sh"` as instructed by the launcher.

Use a blank drawing only. Tap left Shift after each step. Start maximized,
tile left, try to drag the middle of the right edge with the left button
without a modifier, then maximize again. Note the cursor, actual width
change and bottom border. Close without saving. Share only the summaries.
A tiled border may also be handled by the compositor. If possible repeat
the edge attempt in a floating window with space to its right.

### Compare the application on both desktops

The keepframe frame8 application run restored BorderWidth from 5 to 1.
At mark 6 all 666 restored right-edge hits were HTCLIENT on other windows.
Marks 9 and 10 had SC_SIZE with changing height and fixed width. Maximized
outer size was 1936x1056 with client insets 8,8,8,10. The client height
was 1038 against 1040 in the xdg geometry. The two rows match the observed
strip in size. Its paint source and the expected Windows insets are open.

Use [MEASURE 50769734057](https://github.com/Harvi654/winum/actions/runs/50769734057)
at 24c7fe7 with one running acad.exe and one blank drawing at 100% DPI.
On Wine run `bash "$POPUP_TEST" keepframe app-frame`. This uses the same
temporary BorderWidth and recovery as frame8. On native Windows run
`app-frame-x86_64.exe > frame.txt` from cmd in the extracted bundle.
The generic batch runs both architectures sequentially and would need
two rounds. One x64 round per desktop is sufficient for this comparison.

Focus the restored, floating main window for four seconds with space on
all sides, then maximize and hold for four seconds. Either order works
within 30 seconds. Avoid dialogs and covering the test window. The probe
samples after about a second of stable geometry. Discard unstable blocks.
Only the restored state gets point tests. Each row gives WindowFromPoint
target (R root, C child, O other same-process, ? external or unknown),
direct WM_NCHITTEST on that target and direct root reply. -99 means
unavailable. The observer is a separate thread and process, so these
samples cannot establish physical mouse delivery. The observer never
moves the pointer or sends clicks. Client, work and DWM insets are
relative to the outer rectangle. Wine 11.23 reports GetWindowRect for
DWMWA_EXTENDED_FRAME_BOUNDS, so its DWM value is not independent.

### Matched application results and an opt-in geometry experiment

Both desktops started maximized. Both returned stable samples, an 8 px
frame, maximized outer size 1936x1056 and restored size 1920x1040.
The work and DWM insets agreed. On Windows the maximized client insets
were 8,8,8,8 and restored insets 4,0,4,4. The keepframe control returned
8,8,8,10 and 0,0,0,0. At distances 1, 2 and 4 the Windows root returned
HTLEFT, HTRIGHT and HTBOTTOM on the respective sides. Wine selected
a child with HTCLIENT throughout. The top midpoint matched on both.

[Diagnostic package 50772726009](https://github.com/Harvi654/winum/actions/runs/50772726009)
at db51934 keeps the previous trial and adds client-frame.patch. Use
only on the measured single-monitor setup with the same temporary
BorderWidth and recovery procedure described above.

```bash
bash "$POPUP_TEST" clientframe app-frame
```

Start maximized and focus the drawing for four seconds after starting
the watch, then restore for four seconds. After the probe finishes,
try all three affected edges manually, maximize, check for the lower
strip and close. If restored startup occurs, maximize before starting
the watch. A sample taken before the matching maximized transition
cannot exercise the restored adjustment.

The launcher enables WINUM_CLIENT_FRAME only for this experiment.
The diagnostic changes the client rectangle after WM_NCCALCSIZE in
win32u/window.c for one unowned thick frame per process matching the
observed maximized coordinates. It then tests the Windows insets on
that same window when restored with zero insets. It discards stale
copy bits for altered layouts. The fixed coordinates and post-message
override are diagnostic only. Even a match would leave the underlying
reason for the application's rectangle choice open. Never ship this
override. Run test-client-frame.py with a C compiler for helper checks.

### After the client frame probe

Two clientframe runs matched the native samples on all four sides.
The operator could resize on all sides and saw narrow blue bands along
the restored left, right and bottom edges. A bottom stripe reappeared
when dragging to the top of the desktop to maximize, then went away
after restoring and maximizing with the application button. The probe
had already finished by then. Both shutdowns were reported slow.

To inspect the first run and the next saved application frame probe,
pass the first run directory to frame-history.py in the popup tools.
Check the printed run names. The filter uses the next probe by result
file modification time. It does not infer a build ID from the log.
It prints the last 32 distinct frame transitions, collapsing intermediate
drag dimensions, and the last three driver gaps of at least three seconds.
A keep decision preserves the existing symmetric outer frame. An align
decision requests the work rectangle. Compare the client, outer and
geometry records after each decision. Inspect SC_CLOSE to destruction
when available. Gaps in driver output alone cannot identify a wait.

### Relative frame experiment and next observations

Both clientframe logs showed the drag path selecting align, client
1920x1038, geometry 1920x1040. Button maximization selected keep,
outer 1936x1056 and client 1920x1040. Close to destruction took
97505 and 91873 ms. The driver gaps do not identify their cause.

[Trial 50786729916](https://github.com/Harvi654/winum/actions/runs/50786729916)
at c225d00 replaces the three fixed-size trial patches. The primary
work rectangle is an explicit input because a Wayland configure gives
a size without the desktop panel location. Supply left, top, right and
bottom in pixels at 100% scale for one primary display. The known KDE
setup uses the following command.

```bash
FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" metrics check
```

The trial retains the temporary BorderWidth and recovery procedure.
The compositor maximize path inflates the work area by the system frame
and requests recalculation, even if the outer size is unchanged. The
client override still requires an initial maximized window with the
observed bottom discrepancy. It assumes half-frame restored margins
and an edge-sized discrepancy. These are experimental hypotheses.
The blue frame paint is unchanged. The standalone helper test exercises
a second resolution and a top panel. Multi-display, scaled layouts and
automatic work area detection remain outside the experiment.

Use a blank drawing only. The local message trace can be large and
contain private text. Keep raw logs private. Start maximized, focus
the drawing for four seconds, restore for four seconds and wait for
the probe to finish. Try resizing, drag to maximize, restore and use
the maximize button. Then select a test line with no command active,
press the dedicated Delete key once, wait a second, press Esc and close
without saving. Share only the summaries and visual result.

The Delete summary uses arbitrary window IDs and a 750 ms observation
interval. A command in that interval need not be caused by Delete.
The leader sampler retains up to five minutes at 5 Hz. The close summary
selects observations between SC_CLOSE and destruction if both are known.
Leader state is not a stack trace. For a smaller frame-only comparison
use metrics app-frame without the key or leader diagnostics.

## Metrics trial on Plasma

Trial c225d00 with work rectangle 0,0,1920,1040 produced the same
1936x1056 outer frame at (-8,-8) and 1920x1040 client at (0,0) after
drag maximization and button maximization. The tester observed no white
bottom strip on either path. Restored insets were 4,0,4,4. The restored
border color remains outside this check. This result covers the explicit
work rectangle at scale 1 only.

Close to destruction took 94613 ms and the last driver record followed
1153 ms later. The leader spent 462 of 473 samples in ntsync_schedule
with 5890 ms CPU over 94516 ms. Sampling cannot identify the waited
object or its owner.
