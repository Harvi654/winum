# The names of a cursor of another process, version 4

Status: **replaced by [version 5](../win32u-foreign-cursor-names-v5/README.md), which corrects the test and has the same code.** This one is in step25 and step26, in place of [version 3](../win32u-foreign-cursor-names-v3/README.md), which stays as it is in step24. Not in patches/series. Applies after [win32u-cursor-foreign-process](../../../docs/patches/win32u-cursor-foreign-process.md) and server-keyed-mutex-64bit-key, both change the number of the server protocol. The problem and the fix are described with [version 1](../win32u-foreign-cursor-names/README.md).

## What is new, after the review of step24

- **R147, measured:** Wine shares up to 4 MiB of cursor images of a process and 32 MiB of all. The names were counted with them. Of 243 color cursors of 64x64 with long names another process got **237** images, now 243.
- **The review suggested to publish the image again without the names after a refusal. That isn't enough:** the names of the cursors before have taken the room by then. In the example of the review, 62 cursors of 128x128, 61 names are 6 222 bytes and 2 360 are left. So the server counts the names for themselves, with limits of a quarter: 1 MiB for a process and 8 MiB for all. If they are used up, it keeps the image and leaves the names out, in the same request.
- **A cursor of 252x252 has its names now,** as on Windows. The `todo_wine` is gone.
- A refusal of the server is written to the log. Before it was silent.
- **R148:** the test checks the result of GetObjectW(), and the size of the mask where it is known: 32x64, 252x252, 64x64.

## Validation

| Level | |
| --- | --- |
| L0 | the consolidated series applies with --fuzz=0. win32u, ntdll and the server build here without a warning, x86_64. The full build is step25, run 53054784266, both architectures |
| L1 | [run on Windows 10 and 11](../../../docs/wine-repro/windows-l1-cursor-names3-2026-12-31/README.md), 2027-01-01: 118 of 119 passed. The expected length of a long name was wrong |
| L2 | user32 cursoricon, Weston, x86_64: 5359 tests, 0 failures. The new test as a program of its own, x86_64 and i686: 119 tests, 0 failures. With version 3 it has 3 |
| L3 | a server with room for 16 KiB of names: 243 of 243 images, 0 failures |
| L4 | not run. Version 3 was right in Inventor and AutoCAD with step24 |

<!-- winum-test: l1 -->

## Open

- Images have the same limits as in the released winum. A process with more than 4 MiB of them doesn't share the rest, Windows has no such limit in the test.
- What version 1 lists as open.
