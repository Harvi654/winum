# Read a live foreign static cursor

<!-- winum-test: l1 -->

Windows 10 measured `GetIconInfo` success for a private monochrome
cursor in a second same-bitness process, with hotspot 7,13 and matching
32-by-64 AND/XOR mask checksums 2156d97e and 2cd3e08f. Wine 11.23-2
returned 1402 on x86_64 and i686. Both local controls succeeded.
The separate AutoCAD v3 trace reports 80 foreign icon-handle warnings
and 38 Wayland buffer lookup errors.
[Windows and Wine measurements](https://github.com/Harvi654/winum/blob/0aec6e8/docs/wine-repro/winewayland-webview2/TEST-PLAN.md#windows-and-wine-reference-2026-12-10)

Wine master `f62d10f7ac5acc5ec38615f9b5eae47ed2218a5a` still has the
same relevant cursor lookup as 11.23. The inspected commit history and
WineHQ Bugzilla summary searches for GetIconInfo and cursor/other
process did not identify a matching fix. These searches are bounded.

V1 publishes a copy of static cursor bitmap data to the server, keyed
by the full typed USER handle and its desktop. The owner alone can
publish it. The server discards it at handle destruction or owner exit.
Readers get new local GDI bitmaps. Bounds cap the resource cost. The
foreign path covers static cursor image information. Animated cursors,
general foreign icons, foreign resource names, and other cursor APIs
remain outside this candidate's measured scope. Color cursor behavior
needs L4 and a later differential test if it requires more coverage.

L0, the strict L1 Wine test on Windows, paired L2, independent review
and L4 remain pending. The initial standalone MEASURE above provides
the expected values for the test. The candidate is separate from the
normal patch series.
