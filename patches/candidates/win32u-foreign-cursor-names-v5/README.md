# The names of a cursor of another process, version 5

Status: **candidate**, waits for review. Its test passed on Windows 10 and 11. **[Version 6](../win32u-foreign-cursor-names-v6/README.md) has the same code and a stricter test.** Until then it was in the [consolidated series](../consolidated/README.md) in place of [version 4](../win32u-foreign-cursor-names-v4/README.md). **Only the test is another one,** win32u, ntdll and the server are the same files. So step25 and step26, which were built with version 4, have this code. Not in patches/series.

## Why

The test of version 4 ran on [Windows 10 and 11](../../../docs/wine-repro/windows-l1-cursor-names3-2026-12-31/README.md). One of 119 checks failed, on both and in both architectures: of a cursor name with 255 characters, GetIconInfoExW() returned the first **130**. The value in the test was a guess of ours, so the test was wrong. What matters for the patch held: the other process gets the same as the process of the cursor.

Wine returns all 255, with and without our patches. The test expects 130 now, with `todo_wine` for Wine.

## Validation

| Level | |
| --- | --- |
| L0 | the consolidated series applies with --fuzz=0 and differs from that of version 4 in dlls/user32/tests/cursoricon.c only |
| L1 | **passed on Windows 10 (19045.6466) and 11 (26300.10251),** x86_64 and i686, 2027-01-01: 119 tests, 0 failures, [windows-l1-cursor-names4](../../../docs/wine-repro/windows-l1-cursor-names4-2027-01-01/README.md) |
| L2, L3 | as version 4. The new test as a program of its own, Weston, x86_64 and i686: 119 tests, 1 todo, 0 failures |
| L4 | the same code as version 4: **right in Inventor and AutoCAD with step26,** KDE, kwin 6.8.4, radv, 2027-01-01 |

<!-- winum-test: l1 -->

## Open

- **Long names, measured, Wine isn't changed for it:** Windows returns a name whole up to 129 characters, and from 130 on 130 characters without an end. A path of a module is cut to 129. [The table](../../../docs/wine-repro/windows-l1-cursor-names4-2027-01-01/README.md). Wine returns all of it. That is GetIconInfoEx() in general, not this patch.
- No program is known that has such a long name.
- What version 4 lists as open.
