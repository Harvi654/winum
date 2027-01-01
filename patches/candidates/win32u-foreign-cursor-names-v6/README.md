# The names of a cursor of another process, version 6

Status: **candidate**, its test passed on Windows 10 and 11. In the [consolidated series](../consolidated/README.md) in place of [version 5](../win32u-foreign-cursor-names-v5/README.md). **Only the test is another one,** win32u, ntdll and the server are the same files, so step25 to step28 have this code. Not in patches/series.

## Why

R154 of the [review of step26](../../../docs/compatibility/review-step26.md): the test compared a long name with lstrcmpW(), and the string ended only because the test itself had cleared the structure. Windows returns 130 characters of a longer name and ends the string with the last character of the array, number 259, [measured](../../../docs/wine-repro/windows-l1-cursor-names4-2027-01-01/README.md). So a length that is measured and the end of a string are two things.

Now the names are compared within a limit, and a check of its own fills the structure with 0xcc: 130 characters of the name, and the end at 259. Wine returns all 255 and ends the string there, so the second one is `todo_wine`, the first isn't any more.

## Validation

| Level | |
| --- | --- |
| L0 | the consolidated series applies with --fuzz=0 and differs from that of version 5 in dlls/user32/tests/cursoricon.c only. That test is built as a program of its own, x86_64 and i686 |
| L1 | **passed,** 122 tests, 0 failures, Windows 10 and 11, x86_64 and i686, 2027-01-01, [windows-l1-names5-toolbar](../../../docs/wine-repro/windows-l1-names5-toolbar-2027-01-01/README.md#results) |
| L2, L3 | as version 4. The new test, Weston, x86_64 and i686: 122 tests, 1 todo, 0 failures |
| L4 | the same code: right in Inventor and AutoCAD with step26 and step28, KDE, kwin 6.8.4, radv, 2027-01-01 |

<!-- winum-test: l1 -->

## Open

What [version 5](../win32u-foreign-cursor-names-v5/README.md) lists.
