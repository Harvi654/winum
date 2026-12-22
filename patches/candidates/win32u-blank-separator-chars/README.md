# Blank separator characters history

The [v3 patch](../../../docs/patches/win32u-blank-separator-chars.md)
entered the series on 2026-12-10 for winum-11.23-2.

Inventor 2027 shows a box after some entries of its option lists
("DirectX 11", "Smooth", "Pan", "Orbit"): the strings end in a carriage
return (`L"Pan\r"`) and Wine draws the font's default glyph for it.
Windows draws nothing. Measurements and their history:
[`docs/wine-repro/gdi32-control-char-glyphs/`](../../../docs/wine-repro/gdi32-control-char-glyphs/README.md).

## What it does

`win32u`: in the DIB driver's glyph cache (`cache_glyph_bitmap`) and the
null driver's `get_glyph_bitmap`, a character (not `ETO_GLYPH_INDEX`) out
of U+0009, U+000A, U+000D, U+001C-U+001F, U+0085, U+2029 gets an empty
bitmap and keeps Wine's existing advance; the DIB cache stores it under
the character itself (v2). Nothing else changes: glyph indices,
`GetGlyphOutline`, extents. The Windows behaviour behind it was measured
into a 32-bit DIB with seven fonts; other output paths are outside that
scope.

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

Each architecture must report zero failures and zero skips (v3: 39 checks; v2: 37; v1: 18).

## L0 / L2

`test-run/win32u-blank-separator-chars`: the series with this patch
appended. The dedicated workflow `test-win32u-blank-separator-chars.yml`
builds two variants - the baseline carries the same patch reduced to its
gdi32 test hunk - runs win32u, gdi32, user32 and comctl32 on both
architectures, requires units of every suite and architecture on both
sides, and expects `gdi32.font` to lose exactly ten failures per
architecture. (`test-series.yml` is excluded for this branch.)

## v2 (2026-12-07, after the cross review)

Codex's cross review (`docs/wine-repro/gdi32-control-char-glyphs/cross-review-2026-12-07.md`, no P1)
found three P2: a blank result could be cached under the fallback index
the outline lookup retried with; the test counted ink without checking
that ExtTextOutW (and the DIB, font and face calls) succeeded; the
paired workflow did not require every suite and architecture. v2 fixes
all three and the P3 wording. Its review verified locally on x86-64:
full `gdi32` `font` unit 10 -> 0 failures (75,620 checks per side) -
that is v1 evidence, from the review of v1; v2 and v3 change the
implementation's cache key and the test, so it does not stand for them.
The v2 changes required fresh L1, paired L2 and review.
L1 for v2 passed on Windows 10 19045.6466 (x86_64 and i686, 37 tests,
0 failures, 0 skipped).

The v1 paired runs (47902792427, its duplicates 47903603434 and
47904129837, and the generic 47902741120 started after the Actions
outage) were cancelled before finishing: v1 has no CI L2 result, only
Codex's local x86-64 comparison. v2 paired run: 47911144946.

## v3 (2026-12-07, after the cross review of v2)

The v2 review confirmed the cache fix and found two P2 still partly
open: the test did not check its two SelectObject calls, and the paired
comparison would pass if both variants left out the same unit (for
example `comctl32.i386.listview`). v3 checks both SelectObject calls
(39 checks) and the workflow now lists the expected units of each
suite from the Wine source it built (every `START_TEST` in
`dlls/<dll>/tests/*.c`) and requires exactly those units on both
architectures on both sides. The patch page wording is scoped to the
seven fonts. L1 for v3 passed on Windows 10 19045.6466 (x86_64 and
i686, 39 tests, 0 failures, 0 skipped). v3 paired run: 47917877985 failed in its own compare step: the list of
declared units missed `START_TEST ( scroll )` and `START_TEST( d3dkmt )`
(spaces); with the pattern fixed (`181d23e`), run 47932440112 passed:
L0 on both architectures, 142 units compared, no new failures,
`gdi32.font` 10 -> 0 failures on each architecture.

## Status (2026-12-08)

v3: L0 and paired L2 passed (run 47932440112), L1 passed on Windows 10
19045.6466 (x86_64 and i686, 39 tests, 0 failures, 0 skipped), cross
review of v3 with no open P1 or P2, and L4 passed in Inventor 2027
(DirectX 11) and AutoCAD 2027.1.1 (DirectX 12) with the trial build of
`test-run/winum-11.23-2-trial` (Build Wine run 47949344802: the
winum-11.23-1 series plus d3dcompiler v2 and this patch). The maintainer included v3 on 2026-12-10.
The status of 2026-12-07 is kept below.

## Historical v1 status (2026-12-07)

v1 written; syntax-checked; applies with `--fuzz=0` on Wine 11.23 with
the series' win32u/gdi32 patches. L1 passed on Windows 10 19045.6466
(x86_64 and i686, 18 tests, 0 failures, 0 skipped). At that point the outstanding checks were L0 and
L2 (CI, `test-run/win32u-blank-separator-chars`), cross review (Codex),
L4 (Inventor Application Options, DirectX 11 and 12).
