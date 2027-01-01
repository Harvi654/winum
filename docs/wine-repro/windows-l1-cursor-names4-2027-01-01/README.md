# Windows: the corrected test for the names of a foreign cursor, and the length of a name

A few seconds, no network, no window. Run `run-l1.bat` in the offline VM and send `result-l1.txt`. Artifact `l1-cursor-names4` of "Build Windows measurement package".

1. **cursor-names-l1.exe**, the test of [win32u-foreign-cursor-names-v5](../../../patches/candidates/win32u-foreign-cursor-names-v5/README.md). Against [the third one](../windows-l1-cursor-names3-2026-12-31/README.md) it expects 130 characters of a name of 255, as Windows 10 and 11 returned. Expected: `119 tests executed`, `0 failures`, `exit 0`, for x86_64 and i686.
2. **name-length.exe** measures, it has no expected values. Icons and cursors with names of 1 to 255 characters, in a file with a path of 126 to 258 characters: how many characters do GetIconInfoExW() and GetIconInfoExA() return, and how many are written? LoadImage(), LoadCursor() and CopyIcon(). It prints lengths only. It makes copies of itself in a folder of its own in the temporary folder, and deletes them.

The last line is `END`.

## Results

**Windows 10 (19045.6466) and Windows 11 (26300.10251), 2027-01-01.** [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt). Both are the same.

1. **The test passed:** 119 tests, 0 failures, x86_64 and i686, on both.
2. **The lengths,** the same for cursors and icons, LoadImage() and LoadCursor():

| | Windows | Wine |
| --- | --- | --- |
| name, GetIconInfoExW() | whole up to 129 characters. From 130 on only the first 130, and **the string isn't ended there** | whole, 255 measured |
| path of the module, GetIconInfoExW() | whole up to 129, from 130 on the first 129, ended | whole, 258 measured |
| name, GetIconInfoExA() | whole up to 130, then the first 130 | whole |
| path, GetIconInfoExA(), i686 | as with W | whole |
| path, GetIconInfoExA(), **x86_64** | **only its first character** | whole |
| the copy of CopyIcon() | no names | the same |
| a path of 258 | LoadImage() and LoadCursor() fail, the error isn't set | the handle and its names |

- **Not ended:** the program fills the structure with 0xcc before. With a name of 130 or more the text goes on with something else up to character 259. The last character that isn't 0xcccc is at twice the length of the name, for 1 to 129, and at 259 from 130 on. So a zero is likely written at the length in bytes instead of in characters **[?]**, what lies in between wasn't printed. cursor-names-l1.exe fills the structure with zeros, so it gets 130 characters with an end.
- **Wine isn't changed for it.** A program would get less, and a string without an end. None is known that needs it. The names up to 129 characters are the same.

**Windows Defender reported a threat** during the run, the maintainer didn't note for which file. The output is complete: each program came to its end with exit 0, its folder was removed, and both versions of Windows agree. name-length.exe copies itself to the temporary folder, changes the resources of the copy and loads it, unknown and unsigned. That may look like malware to a heuristic **[?]**. The source is here, and the log of run 53060502013 has the SHA-256 of the files.

Wine, 2027-01-01, Weston, x86_64 and i686: 119 tests, 1 todo, 0 failures. name-length.exe: names and paths come back in their full length, up to 255 and 258 characters, in vanilla 11.23 too. The copy of CopyIcon() has no names in Wine.
