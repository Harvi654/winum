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
