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
