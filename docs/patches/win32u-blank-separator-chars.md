# win32u-blank-separator-chars.patch

<!-- winum-test: l1 -->

- **DLL:** `win32u` (`dlls/win32u/font.c`, `dlls/win32u/dibdrv/graphics.c`), test in `gdi32`
- **Status:** in `patches/series` since 2026-12-10, v3 (history in the [candidate README](../../patches/candidates/win32u-blank-separator-chars/README.md))
- **Target:** winum-11.23-2

## Symptom

Inventor 2027 Application Options: "DirectX 11□" (Hardware), "Smooth□"
(Display quality), "Pan□", "Orbit□" (middle mouse button) - a box after
the text; "DirectX 12" and "Zoom" have none. Windows shows no box.

## Cause

The boxed strings end in a carriage return (`WINEDEBUG=+combo,+listbox`:
`L"Pan\r"`, `L"Orbit\r"`, `L"Smooth\r"`, `L"DirectX 11\r"`). Six of the
seven measured Windows fonts, and Wine's Tahoma, map no glyph to U+000D
(Segoe UI maps it to a blank glyph). Windows' `ExtTextOutW` draws
nothing for it - and for U+0009, U+000A, U+001C-U+001F, U+0085, U+2029 -
in all seven measured fonts, also where the font has a glyph (U+2029 in Tahoma), and
the extent of "Pan\r" still grows; other unmapped characters (U+0001,
U+000B, U+000C, U+007F, U+0378, U+E000) are drawn as glyph 0, which is
a box in Microsoft's fonts too. Measured into a 32-bit DIB with seven
fonts; U+000D is mapped to a glyph in Segoe UI and still drawn blank. Wine draws glyph 0 for all of them
(`cache_glyph_bitmap` in the DIB driver, `get_glyph_bitmap` in the null
driver).

## Fix

For those nine characters, when the string is characters
(not `ETO_GLYPH_INDEX`), the glyph is drawn empty and its advance kept.
In plain words: Wine leaves line and segment separators blank when it
draws text, as Windows does.

## How it was found

`docs/wine-repro/gdi32-control-char-glyphs/` (three MEASURE rounds,
Windows 10 offline VM, seven fonts, x64 and x86).

## Validation

| Level | Result |
| --- | --- |
| L0 | v3 passed 2026-12-08: the winum-11.23-1 series plus v3 builds with `--fuzz=0` for x86_64 and i386, [run 47932440112][l2v3] (`181d23e`) |
| L1 | v1 passed 2026-12-07: Windows 10 19045.6466 offline VM, x86_64 and i686, 18 tests, 0 failures, 0 todo, 0 skipped (run twice). v2 passed 2026-12-07: same VM, x86_64 and i686, 37 tests, 0 failures, 0 todo, 0 skipped. v3 passed 2026-12-07: same VM, x86_64 and i686, 39 tests, 0 failures, 0 todo, 0 skipped |
| L2 | v3 passed 2026-12-08, [run 47932440112][l2v3]: win32u, gdi32, user32 and comctl32 paired against the same series with only the gdi32 test hunk; 71 declared units on x86_64 and i386 present on both sides, 142 units compared, no new failures; `gdi32.font` 10 -> 0 failures on each architecture, every other unit unchanged |
| Cross review | v1: Codex 2026-12-07, no P1, three P2 fixed in v2 (`docs/wine-repro/gdi32-control-char-glyphs/cross-review-2026-12-07.md`); v2: Codex 2026-12-07, no P1, the cache fix confirmed, two P2 partly open (SelectObject checks, unit-level CI coverage) and one P3, fixed in v3; v3: Codex 2026-12-07, both P2 resolved, no new P1 or P2 |
| L4 | v3 passed 2026-12-08 (maintainer), trial build [run 47949344802][trial] (`test-run/winum-11.23-2-trial`, `07e6450`: the winum-11.23-1 series plus d3dcompiler-blob-part-root-signature v2 and this patch v3; `winum-11.23-2-x86_64.tar.xz` SHA-256 `be74f53933ae73f1dec1acc10a4f490b79b675c7a91878def284c76487752714`, BUILDINFO lists the patch as `279e55f78dc187af`), started with `INV_WINE=system` and its `bin` first in `PATH`, RX 9060 XT. Inventor 2027 on a copy of its prefix, Graphics Driver DirectX 11 (DXVK; `win32u` builtin): the Application Options lists show no boxes; part, assembly, drawing, save/reopen and restart work. AutoCAD 2027.1.1 on `/mnt/nvme/acad-gfx`, DirectX 12 (vkd3d-proton with DXVK's `dxgi`, `concrt140=native,builtin`; Graphics Performance diagnosis all green): dialogs without boxes, orbit, ViewCube, dynamic input, save/reopen and restart work. 0 stub exceptions, asserts or device-lost lines in either log. Inventor with DirectX 12 was not part of this run; the patch changes GDI text drawing only |

## Open

- The XRender text path of `winex11.drv` is not changed (other DLL).
- Widths of these characters are not changed: Windows gave U+000D
  different widths between runs; not modelled.

## Notes for a Wine bug report

In words: Inventor 2027 list entries end in "\r"; Wine draws a box after
them. Windows 10 ExtTextOutW draws nothing for U+0009, U+000A, U+000D,
U+001C-U+001F, U+0085 and U+2029 into a 32-bit DIB in each of the
seven fonts measured (Tahoma, MS Shell Dlg, MS Shell Dlg 2, Segoe UI,
Microsoft Sans Serif, Arial, Courier New), while
drawing the default glyph for other missing characters. Test:
`test_ExtTextOut_blank_chars` (synthetic, gdi32).

## History

- v1 2026-12-07: first version.
- v3 2026-12-07: the test checks both SelectObject calls (39 checks); wording scoped to the seven fonts (cross review of v2).
- v2 2026-12-07: blank result cached under the character, not a fallback index; the test checks the calls it relies on; header scoped to the measured fonts and DIB path (cross review P2/P3).

[l2v3]: https://github.com/Harvi654/winum/actions/runs/47932440112
[trial]: https://github.com/Harvi654/winum/actions/runs/47949344802
