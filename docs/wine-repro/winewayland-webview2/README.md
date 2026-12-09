# Embedded WebView2 under native Wayland

Inventor 2027 Home and AutoCAD 2027 Start can show a blank embedded page. The investigation targets Wine behavior shared by applications. It begins with a GDI-only control so that WebView2 startup, software frame production, GPU sharing, and Wayland presentation can be tested independently.

| Evidence | Finding |
| --- | --- |
| Confirmed in Wine source | Wine 11.23 still excludes a foreign top-level window from the local DCE surface lookup. The Wayland driver supplies a window-surface backend and lacks the X11 GetDC drawable path. |
| Historically confirmed, 2026-10-26 | Both processes logged WM_PAINT. After pointer input and with GdiFlush, X11 showed 48,028 blue pixels, native Wayland zero, and the draft transfer restored 47,619. The same-process panel remained visible. |
| Historically confirmed, Inventor | The bridge restored initial Home visibility and focused New/Cancel. Later testing reported very slow, glitchy operation and blurry fractional-scale text. There is no profiling attribution. |
| Reported, AutoCAD candidate v2 on Plasma 6 | Start appeared completely white versus grey on the baseline, while Open rendered normally. There is no matched GDI or WebView2 measurement linking the color change to stacking or the Inventor failure. |
| Open | Current GDI visual result, whether either CAD runtime uses the implicated path today, and whether frame production or GPU/DirectComposition support is an additional dependency. |

Use the [test plan](TEST-PLAN.md) first. See the [dependency tree](DEPENDENCY-TREE.md), [source research](RESEARCH.md), [architecture options](ARCHITECTURE-OPTIONS.md), and [handoff](HANDOFF.md) for the exact build pair.

## Reproducer provenance

`child-paint.c` and `check-screenshot.py` are unchanged copies from
[Autodesk-Inventor-for-Linux at efefac188c6a5faf4a76ba53398460174c4847e3](https://github.com/Harvi654/Autodesk-Inventor-for-Linux/tree/efefac188c6a5faf4a76ba53398460174c4847e3/docs/wine-repro/winewayland-cross-process-gdi).
The C source retains its original LGPL-2.1-or-later notice. The
`measure.list` builds both PE architectures with the existing bundle
workflow. Run the executables individually for this interactive test.
