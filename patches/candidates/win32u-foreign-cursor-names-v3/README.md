# The names of a cursor of another process, version 3

Status: **replaced by [version 4](../win32u-foreign-cursor-names-v4/README.md)** after its review. In step22 to step24, stays as it is. Applies after [win32u-cursor-foreign-process](../../../docs/patches/win32u-cursor-foreign-process.md). The problem and the fix are described with [version 1](../win32u-foreign-cursor-names/README.md).

## What is new, after the review of step21

- **R137, measured:** what Wine shares of a cursor may have 256 KiB. The names were a part of it, so a cursor that just fitted before didn't fit anymore, and another process got no image at all. A color cursor of 252x252 with a name shows it. The names are a separate part now, behind the image, and they are left out if there is no room. A cursor without names has the same data as in the released winum.
- **R138:** odd lengths, a number above 65535, a number together with a name, and names without a module are refused.
- **R139:** the test asks the first process for what is known: a module, the number, the name. It has no fixed path, because Windows gives none for system cursors. It compares the size of the image too.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step18 with --fuzz=0 and builds here, x86_64. The build is step22 |
| L1 | the test of version 2: **Windows 10 and 11, x86_64 and i686, 50 tests, 0 failures**, [results](../../../docs/wine-repro/windows-l1-cursor-names-2026-12-31/README.md). The longer test of this version: **the same four, 81 tests, 0 failures**, 2026-12-31, [results](../../../docs/wine-repro/windows-l1-cursor-names2-2026-12-31/README.md) |
| L2 | user32 cursoricon, x86_64, Weston: no failure. The new test alone, x86_64 and i686: none, 2 with version 2, 14 without the patch |
| L3 | as version 1 |
| L4 | version 1: Inventor with step19 and step20, AutoCAD with step20. This version: both with step24, 2026-12-31, right (the maintainer), Inventor with DirectX 12 |

<!-- winum-test: l1 -->

## Open

- For a cursor that is so large the other process gets no names. Windows gives them, measured. The driver then draws the image instead of taking the shape of the system, so nothing is lost on the screen.
- What version 1 lists as open.
