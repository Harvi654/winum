# Foreign static cursor candidate, v1

The [patch page](../../../docs/patches/win32u-cursor-foreign-process.md)
records the measured evidence and scope. Apply the series to Wine 11.23
with `--fuzz=0`. The user32 test command is
`user32_test-ARCH.exe cursoricon foreign-only`. The trial's paired jobs
run the same strict test on both sides, with the fix on the series side.

X11 and Wayland both use the same common lookup. Candidate status remains
pending until the paired suites and Windows reference test complete. Use
KDE L4 for the AutoCAD Start Page and Inventor Home cursor and compare
X11 behavior against baseline on the same display. Check ordinary
pointer shapes, deliberate cursor hiding, and switching between local
and foreign cursor regions. Return filtered results.
