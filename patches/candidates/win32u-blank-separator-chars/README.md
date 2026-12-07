# Blank separator characters candidate

Inventor 2027 shows a box after some entries of its option lists
("DirectX 11", "Smooth", "Pan", "Orbit"): the strings end in a carriage
return (`L"Pan\r"`) and Wine draws the font's default glyph for it.
Windows draws nothing. Measurements and their history:
[`docs/wine-repro/gdi32-control-char-glyphs/`](../../../docs/wine-repro/gdi32-control-char-glyphs/README.md).

## What it does

`win32u`: in the DIB driver's glyph cache (`cache_glyph_bitmap`) and the
null driver's `get_glyph_bitmap`, a character (not `ETO_GLYPH_INDEX`) out
of U+0009, U+000A, U+000D, U+001C-U+001F, U+0085, U+2029 gets an empty
bitmap and keeps its cell advance. Nothing else changes: glyph indices,
`GetGlyphOutline`, extents.

Not covered: the X11 driver's XRender text path (`winex11.drv`,
`xrenderdrv_ExtTextOut`, used for DCs on X drawables rather than window
surfaces); another DLL, a separate topic if a program needs it.

## Test

`dlls/gdi32/tests/font.c`, `test_ExtTextOut_blank_chars`, in Tahoma at
-13 pixels on a 32-bit DIB, ink only (Windows gave U+000D different
widths between runs, so widths are not checked):
- glyph 0 (`ETO_GLYPH_INDEX`) and U+0001, U+000B, U+000C, U+007F, U+0378
  are drawn (controls, pass on vanilla Wine too);
- each of the nine characters alone draws nothing (fails on vanilla
  Wine);
- "Pan\r" draws the same number of pixels as "Pan" (fails on vanilla).
Skips when Tahoma is not selected.

## L1 (offline Windows 10 VM)

Build from the repository root with both MinGW compilers:

```bash
export L1_OUT=./out/win32u-blank-separator-chars-l1
bash scripts/build-l1-win32u-blank-separator-chars.sh "$L1_OUT"
```

The script takes the test lines from the candidate patch itself. In the
VM, from the directory with the two executables:

```bat
ver | findstr /i /c:"Windows"
font-l1-x86_64.exe font | findstr /i /c:"tests executed" /c:"Test failed" /c:"Test skipped"
font-l1-i686.exe font | findstr /i /c:"tests executed" /c:"Test failed" /c:"Test skipped"
```

Each architecture must report zero failures and zero skips (18 checks).

## L0 / L2

`test-run/win32u-blank-separator-chars`: the series with this patch
appended; `test-series.yml` builds both variants and compares the test
units (group g2 holds win32u and gdi32).

## Status (2026-12-07)

v1 written; syntax-checked; applies with `--fuzz=0` on Wine 11.23 with
the series' win32u/gdi32 patches. L1 passed on Windows 10 19045.6466
(x86_64 and i686, 18 tests, 0 failures, 0 skipped). Pending: L0 and
L2 (CI, `test-run/win32u-blank-separator-chars`), cross review (Codex),
L4 (Inventor Application Options, DirectX 11 and 12).
