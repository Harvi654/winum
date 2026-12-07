# Control characters in GDI text (trailing carriage return)

## The problem as the user saw it

Inventor 2027 under winum-11.23-1: in Application Options, some list
entries end in a box - "DirectX 11□" (Hardware, Graphics Driver),
"Smooth□" (Display quality), "Pan□" and "Orbit□" (middle mouse button)
- while "DirectX 12" and "Zoom" do not. Windows shows no box.

## What the strings are

`WINEDEBUG=+combo,+listbox` while opening those lists (2026-12-07):

    18 L"DirectX 11\r"
    11 L"DirectX 12"
    24 L"Orbit\r"
    34 L"Pan\r"
     3 L"Smooth\r"
     7 L"Zoom"

The boxed entries end in a carriage return (U+000D); the others do not.

Wine's own Tahoma (`share/wine/fonts/tahoma.ttf` of the winum build)
maps no character below U+0020 (`fc-query` charset starts at `20`).

## Open question

Does Windows draw nothing for the CR because its fonts map U+000D to a
blank glyph, or because GDI / user32 skip control characters whatever
the font? That decides where a fix belongs (Wine's fonts or
win32u/gdi32/user32).

## MEASURE program

`control-char-measure.c` (original code, no vendor data). For Tahoma,
MS Shell Dlg, MS Shell Dlg 2, Segoe UI, Microsoft Sans Serif, Arial and
Courier New at -13 pixels it prints: the face actually selected; for
U+000D, U+000A, U+0009, U+0001, U+001F, U+007F, U+200B, U+200E, U+FEFF
the glyph index with and without `GGI_MARK_NONEXISTING_GLYPHS`, ABC
widths and extent; the extents of "Pan" and "Pan\r"; and whether
`ExtTextOutW`, `DrawTextW` (single and multi line) and `TabbedTextOutW`
draw the same pixels for "Pan" and "Pan\r" (ink count and rightmost
inked column on a 32-bit DIB).

Build (Arch: `pacman -S mingw-w64-gcc`):

    x86_64-w64-mingw32-gcc -O1 -o control-char-measure-x64.exe control-char-measure.c -lgdi32 -luser32
    i686-w64-mingw32-gcc   -O1 -o control-char-measure-x86.exe control-char-measure.c -lgdi32 -luser32

Run both in the offline Windows 10 VM (`> windows-x64.txt`) and under
winum in a clean prefix (`> wine-x64.txt`); only the text comes back.

## Results 1 (2026-12-07, program a131c2c)

Windows 10 offline VM, x64 and x86 identical; Wine = winum-11.23-1 in a
clean prefix (Segoe UI, Microsoft Sans Serif, Arial and Courier New are
substituted by Liberation Sans there; Tahoma and MS Shell Dlg (2) are
Wine's own Tahoma).

- Windows: U+000D is not in any of the fonts except Segoe UI
  (`GGI_MARK_NONEXISTING_GLYPHS` gives 0xffff in Tahoma, MS Shell Dlg,
  Microsoft Sans Serif, Arial, Courier New; Segoe UI maps it to glyph
  2). The extent of "Pan\r" is larger than that of "Pan" (Tahoma 34 vs
  21, Arial 33 vs 23), yet `ExtTextOutW`, single- and multi-line
  `DrawTextW` and `TabbedTextOutW` draw exactly the same pixels for
  "Pan\r" as for "Pan" in every font (`same=yes`).
- Wine: U+000D is missing as well, the extents grow the same way, but
  `ExtTextOutW`, single-line `DrawTextW` and `TabbedTextOutW` draw a
  box after "Pan" in every font (`same=no`); multi-line `DrawTextW`
  treats the CR as a line end and matches.
- Also different: Wine's Tahoma has no U+200B, U+200E, U+FEFF (Windows'
  Tahoma maps them to zero-width glyphs) and maps U+007F to a glyph
  (Windows: missing).

So Windows' fonts do not have a blank glyph for CR. Either GDI does not
draw control characters (but still advances), or the `.notdef` glyph of
Microsoft's fonts is blank while Wine's Tahoma and Liberation Sans
draw a box. Round 2 of the program draws glyph 0 directly
(`ETO_GLYPH_INDEX`) and missing characters that are not control
characters (U+0378, U+E000) to tell the two apart.

## Results 2 (2026-12-07, program 76aae21)

Windows 10 offline VM, x64; Wine = winum-11.23-1, clean prefix.

| | Windows | Wine |
| --- | --- | --- |
| glyph 0 drawn with `ETO_GLYPH_INDEX` | ink in every font (Tahoma 54, MS Shell Dlg 40, Segoe UI 58, Arial 44, Courier New 40) | ink (Tahoma 72, Liberation Sans 68) |
| U+0378 alone (unassigned, missing) | ink = glyph 0 | ink = glyph 0 |
| U+E000 alone (private use, missing) | ink | ink |
| U+0001 alone (control, missing) | ink = glyph 0 | ink = glyph 0 |
| **U+000D alone (missing)** | **no ink in every font** | ink = glyph 0 |

Microsoft's `.notdef` glyphs are drawn (they are boxes), and other
missing characters, including the control character U+0001, are drawn
as that box. Only the carriage return draws nothing, in every font,
while it still takes horizontal space (the extent of "Pan\r" is larger
than that of "Pan"). So it is GDI, not the fonts: Windows draws no
glyph for U+000D in `ExtTextOutW` (and through it in single-line
`DrawTextW` and `TabbedTextOutW`). Wine draws the default glyph.

Note: the width Windows gives U+000D is not stable between runs of the
same program (MS Shell Dlg 2: extent of "\r" 13 in round 1, 6 in round
2; Microsoft Sans Serif 4 and 6). A test checks the ink only, not the
width.

Next: measure the other line and paragraph separators alone (U+000A,
U+0009, U+000B, U+000C, U+0085, U+2028, U+2029) so the fix covers
exactly the characters Windows leaves blank, then a test in
`dlls/gdi32/tests/` and a patch in win32u's text output.
