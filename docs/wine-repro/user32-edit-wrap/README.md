# Multiline EDIT replacement and line reads

During DIM hover one multiline EDIT under an Afx parent accounted for
10,641 ms of inclusive WM_SETTEXT spans in a 14,543 ms marked interval.
Every completed replacement was followed by EM_GETLINE. Other controls
were fast. The trace alone cannot identify the expensive implementation
or establish the contents, visibility or formatting width of the control.

Run `bash "$POPUP_BASE" clean edit-wrap` in the Wayland trial environment.
The runner creates a disposable prefix and traces DLL loads only.
On each native Windows host use a fresh copy of the same measure-bundle
from run 51042794565, run run-measure.bat and keep both result files
and exitcodes.txt. Record OS build, DPI, available fonts and VM status.

The probe creates hidden Unicode multiline EDIT controls. Each row has
two warm-ups and 32 measured replacements using a requested Arial font.
Compare repeated synthetic short values, prose, alternating short/prose,
an unbroken token and prose with ES_AUTOHSCROLL at the same width.
The last alternating input is prose. The reported formatting width, line
count and first line length help distinguish wrapping differences.
Set timings exclude line reads. Read timings include EM_GETLINECOUNT
and all EM_GETLINE calls. Both use microseconds. The full text is checked
after each iteration. A clean exit only confirms successful execution.
Compare within-host ratios first. Font substitution and VM scheduling
can affect absolute time. No performance threshold is asserted.

## Initial comparison on ffedde6

Windows 10 and 11 and clean Wine 185bd83 completed all 30 cases on
each architecture. None of the 5,760 timed sets reached 16 ms. Maximum
observed WM_SETTEXT times in microseconds were as follows.

| Host | x86_64 | i686 |
| --- | ---: | ---: |
| Windows 10 | 3791 | 2321 |
| Windows 11 | 1356 | 1139 |
| Wine Wayland | 665 | 762 |

All four native results agreed on formatting width, line count and first
line length. For the prose case the native and Wine line counts were
7 vs 1 at width 0, 50 vs 1 at 1, 49 vs 1 at 8, 10 vs 14 at 54, 2 vs 2
at 307 and 1 vs 1 at 640. At width 8 both reported formatting width 8.
Wine 11.23 EDIT_BuildLineDefs_ML gates wrapping on formatting width
exceeding the average character width. Font metrics may differ by host.

The slow application control had a creation and last client size of
1000 by 1000 and ES_MULTILINE without ES_AUTOHSCROLL. This probe did
not test that geometry or establish its effective formatting rectangle.
The narrow-field difference alone does not explain the hover delay.

## Long replacement follow-up

Use `bash "$POPUP_BASE" clean edit-long` for the hidden 1000 by 1000
multiline EDIT. On Windows run the new bundle in a fresh directory.
The bundle includes the original width sweep as a control. Compare
result-edit-long files from the same commit, recording OS and DPI.

The application trace associated 228 slow sets with a median of seven
line reads, 557 units total and 81 on the first read. These aggregates
do not reveal text, separators, font, tabs or effective formatting width.
The synthetic cases are hypotheses. No application strings are needed.

* coord7, short122, prose557 and prose622 vary input length. after_short
  measures the 557-unit set after an untimed seven-unit replacement.
* nowrap enables ES_AUTOHSCROLL. Compare with prose557.
* hard7 inserts six CRLF boundaries in a 557-unit digit and space
  sequence. soft_full uses the same content without separators.
* soft81 and hard81 use a formatting width based on the first 81 units.
  prose81 and token81 compare prose with a continuous digit string.
* tabs and tabs_nowrap exercise tab expansion with and without wrapping.

Each phase warms up twice and reports 32 samples. Set and read timings
are microseconds. The latter includes the count and all line reads.
lines, first and units describe the final readback. The full text is
checked separately. loop_cpu_ms is coarse thread CPU time for the whole
measured loop including verification and any resets (-1 if unavailable).
Compare ratios on each host. A clean exit does not assert a speed target.

## Comparison on a43966c

Windows 10, Windows 11 and clean Wine 185bd83 each completed 14 cases
on x86_64 and i686. None of the 2688 timed sets reached 16 ms. Maximum
set times in microseconds (x86_64 / i686) were 1227 / 1073 on Windows 10,
859 / 777 on Windows 11 and 6310 / 4983 on Wine. Even hard7 and soft_full,
which read back seven lines and 557 units with an 81-unit first line,
did not reproduce the application delay. The application returned
81,81,81,81,81,114,38 in 227 of 228 slow sets and
81,81,81,81,81,183,34 once. Line lengths cannot establish break types.

Both native systems reported seven lines for soft81 and hard81 on both
architectures. Wine reported two and thirteen respectively. On x86_64,
for a calibrated width of 645 pixels, the effective formatting width
was 645 on Windows 10 and 637 on Wine. Treat this difference separately
from timing and check margins before comparing the wrapping algorithm.

## Repeated control workload

Bundle 51082400582 embeds the common controls v6 dependency. The test
alternates a short coordinate with 500 synthetic padding units and a
57-unit suffix. It uses ASCII, SOH, US, DEL, mixed and repeated SOH cases.
The real control code is unknown. Use compare.py on Wayland to check
format width, line count, first line length and total read units between
clean and fallback. Each binary also checks text round trips. Send the
Windows batch results separately. Font metrics can differ between hosts.

### Wine comparison on 2026-12-22

Median WM_SETTEXT time in microseconds, 32 timed iterations per case.
Clean 185bd83 (50909429730) and fallback 9b6b87c (51082554554)
used the same v6 bundle 35f8e0d on Wayland.

| Case | x86_64 clean | x86_64 fallback | i686 clean | i686 fallback |
|---|---:|---:|---:|---:|
| ascii | 1056 | 1069 | 1154 | 1150 |
| soh | 30222 | 3347 | 33291 | 5216 |
| us | 9983 | 1151 | 10997 | 1820 |
| del | 10980 | 1147 | 12024 | 1818 |
| mixed | 28003 | 3308 | 33516 | 5168 |
| again | 28744 | 3361 | 31577 | 5216 |

All 12 pairs agreed on format width, line count, first line length and
total read units. All text round trips passed. Sets taking at least
16 ms fell from 192/384 to 0/384. The ASCII median stayed close,
although its p95 rose from 1066 to 1300 us on x86_64 and from 1174
to 1487 us on i686 in this run. Repeat before interpreting that tail.

### Windows 10 and 11 comparison on 2026-12-22

All four edit-control runs exited successfully. All 768 timed sets
finished in under 16 ms. Maximum elapsed times were 1820 and 1697 us on
Windows 10 and 793 and 833 us on Windows 11 (x86_64 then i686). Some
Windows 10 CPU times were unavailable. The table uses elapsed medians
in microseconds. Layout columns give line count and first line length
in UTF-16 units. All runs reported format width 994 and 557 units read.

| Case | Win10 x64 | Win10 i686 | Win11 x64 | Win11 i686 | All Windows layouts | Both Wine layouts |
|---|---:|---:|---:|---:|---:|---:|
| ascii | 320 | 388 | 315 | 337 | 4/142 | 5/123 |
| soh | 695 | 734 | 501 | 506 | 5/124 | 5/109 |
| us | 87 | 78 | 76 | 72 | 1/557 | 1/557 |
| del | 152 | 142 | 134 | 134 | 3/248 | 1/557 |
| mixed | 689 | 727 | 536 | 551 | 5/124 | 5/109 |
| again | 705 | 681 | 495 | 505 | 5/124 | 5/109 |

Only US matched both line metrics across Wine and Windows. The differences
already existed in clean and stayed unchanged in fallback. Check actual
font realization and control glyph widths separately before attributing
the breaks to the wrapping algorithm. DEL here is U+007F in a string,
independent of the physical Delete key. This is a MEASURE comparison.
The Wine test suite still needs separate validation.

## Isolate the source of line length differences

Run `bash "$POPUP_BASE" fallback edit-metrics`. Use the printed bundle
directory from run 51100774523 on Windows 10 and 11. Run the batch file
from a fresh copy on each system. Compare both architectures.

The requested fonts are Segoe UI (f0) and Arial (f1) at height -12.
The test records the realized face, DPI, average width, glyph index
(65535 means missing), GDI extent of 24 repeated units, Uniscribe first
advance and total width. Glyph numbers are font-specific. The fit column
counts logical widths that fit in the EDIT format rectangle. Compare it
with the first line length. w0, w1 and w2 report actual width and first
line length at one pixel below, exactly at and one pixel above the
24-unit advance when that width is usable.

Check font substitution first, then GDI and Uniscribe, then EDIT.
In Wine 11.23 comctl32_v6 EDIT_BuildLineDefs_ML decrements a zero-based
index while subtracting advances and later uses the index as a count.
An exact-fit case can isolate this potential one-unit error. It cannot
alone explain a 19-unit difference or the DEL case. Check ordinary
words, hard breaks, tabs, combining marks, surrogate pairs, RTL,
caret placement and selection before changing shared code.

### Metrics comparison, 2026-12-22

All eight rows of 6de0a19 matched across Windows 10 and 11 on both
architectures. The actual fonts differed on Wine in the disposable
prefix. All runs used 96 dpi and a natural format width of 994 pixels.
Entries below are first logical advance, fitting units and first line
length. Arial and Segoe UI both resolved to Liberation Sans on Wine.

| Input | Windows Segoe UI | Windows Arial | Wine 9b6b87c |
|---|---|---|---|
| X | 7/142/142 | 7/142/142 | 8/124/123 |
| U+0001 | 8/124/124 | 4/248/248 | 9/110/109 |
| U+001F | 0/557/557 | 0/557/557 | 0/557/557 |
| U+007F | 4/248/248 | 4/248/248 | 0/557/557 |

For nonzero advances, the Windows boundaries gave 23, 24 and 24.
Wine kept the original 994 pixels. EDIT_is_valid_format_rect rejects
a new width below the old text width. EDIT_SetRectNP then takes the
client rectangle and adds margins. The Wine w0..w2 values therefore
do not measure the requested boundaries. U+007F needs separate work
on Uniscribe control handling with matched fonts.

### Boundary probe

Run `bash "$POPUP_BASE" fallback edit-boundary` then repeat on wrap.
Bundle 51103577218 uses 96 X characters. m0 resizes the window, m1
uses EM_SETRECTNP before text, m2 after text and m3 uses EM_SETRECT
after text. Compare wanted and actual first. before is the line length
immediately after the operation, first and next follow a fresh set.
The unpopulated m1 starts with zero. Compare m0 to 23/24/24 when the
width matches and the advances agree. Preserve the 12 native rows for
the separate formatting rectangle investigation.

### Boundary results, bundle 51103577218

Windows 10 and 11 agreed on both architectures in all 12 samples.
At 24 advances minus one pixel, exactly 24 and one pixel above, the
first length and second line index were 23/24/24 and the line counts
were 5/4/4. The pre-replacement lengths matched except for the empty
m1 control (0/0/0). All four modes retained the requested widths.

| System and mode | Wanted px | Actual px | First length | Lines |
| --- | --- | --- | --- | --- |
| Windows, m0 through m3 | 167/168/169 | 167/168/169 | 23/24/24 | 5/4/4 |
| fallback 9b6b87c, m0 | 191/192/193 | 191/192/193 | 22/23/23 | 5/5/5 |
| fallback, m1 | 191/192/193 | 185/186/187 | 22/22/22 | 5/5/5 |
| fallback, m2 and m3 | 191/192/193 | 994/994/994 | 96/96/96 | 1/1/1 |

Both Wine architectures agreed. Compare at the measured advance (7 px
on Windows, 8 px here on Wine). Run edit-boundary on wrap to isolate
m0, then on rect to check all four modes. Run edit-metrics to separate
remaining glyph and control-character differences.

### First Linux retest

On both architectures wrap 5c982e6 matched the native m0 lengths,
while m1 lost six pixels and m2/m3 retained 994. With rect 8190ece
all twelve samples matched the native line counts, lengths and next
indices at the respective advances. The X and U+0001 fit/first pairs
were 124/124 and 110/110. U+007F still had zero advance.

AutoCAD became unresponsive with DIM active during the first rect
normal session. The user interrupted it. The maintainer then exercised
dimensioning and text input on fallback 9b6b87c, wrap 5c982e6 and rect
8190ece. Each normal session exited with status 0 and restored the
registry. The hang did not recur. Its cause remains unknown. Keep both
EDIT changes as integration candidates pending further validation.
After closing the prefix, check the interrupted normal session using
`bash "$POPUP_DIR/recover-normal.sh" "$log"` with the exact logs directory.
Only use this for the latest run. Compare fallback, wrap and rect on
a disposable drawing. During a freeze run `python3 -B "$POPUP_DIR/dim-hang.py"`
in another terminal before interrupting. This samples CPU ticks for
surviving threads and leader wait channels over five seconds. It cannot
identify a specific blocked function or prove a deadlock.
