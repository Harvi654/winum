# Windows: the corrected test for the names of a foreign cursor, and the length of a name

A few seconds, no network, no window. Run `run-l1.bat` in the offline VM and send `result-l1.txt`. Artifact `l1-cursor-names4` of "Build Windows measurement package".

1. **cursor-names-l1.exe**, the test of [win32u-foreign-cursor-names-v5](../../../patches/candidates/win32u-foreign-cursor-names-v5/README.md). Against [the third one](../windows-l1-cursor-names3-2026-12-31/README.md) it expects 130 characters of a name of 255, as Windows 10 and 11 returned. Expected: `119 tests executed`, `0 failures`, `exit 0`, for x86_64 and i686.
2. **name-length.exe** measures, it has no expected values. Icons and cursors with names of 1 to 255 characters, in a file with a path of 126 to 258 characters: how many characters do GetIconInfoExW() and GetIconInfoExA() return, and how many are written? LoadImage(), LoadCursor() and CopyIcon(). It prints lengths only. It makes copies of itself in a folder of its own in the temporary folder, and deletes them.

The last line is `END`.

## Results

**Windows: not run yet.**

Wine, 2027-01-01, Weston, x86_64 and i686: 119 tests, 1 todo, 0 failures. name-length.exe: names and paths come back in their full length, up to 255 and 258 characters, in vanilla 11.23 too. The copy of CopyIcon() has no names in Wine.
