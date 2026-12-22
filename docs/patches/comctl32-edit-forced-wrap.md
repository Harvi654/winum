# v6 EDIT forced line breaks

Candidate only. On 96 dpi Wine 11.23 a multiline v6 EDIT returned 123
repeated X characters where its logical advances fit 124. Windows 10
and 11 retained the whole fitting prefix on x86_64 and i686.
See the [measurements](../wine-repro/user32-edit-wrap/README.md#metrics-comparison-2026-12-22).

EDIT_BuildLineDefs_ML in dlls/comctl32_v6/edit.c subtracts widths from
the end of an unbreakable run and uses the resulting last index as a
count. Trial 5c982e6 keeps a count, leaves at least one unit, checks
for a surrogate pair at the break and invalidates the longer analysis
before shaping the shortened line. This affects v6 multiline controls
in all applications. Check that the added shaping preserves DIM latency.
User32, GDI, explicit rectangle policy and installed fonts are unchanged.

Run edit-boundary and edit-metrics with fallback and wrap, then retest
AutoCAD with wrap normal. The Wine test is pending native verification.
Check complex scripts, combining characters, caret movement, selection,
word boundaries, tabs and hard breaks before promotion. The separate
11.23-2 release does not contain this candidate.
