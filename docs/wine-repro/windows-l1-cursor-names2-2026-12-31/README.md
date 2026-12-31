# Windows: the user32 test for the names of a foreign cursor, second version

A few seconds, no network, no window, nothing is changed. Run `run-l1.bat` in the offline VM and send `result-l1.txt`.

It is the test of [win32u-foreign-cursor-names-v3](../../../patches/candidates/win32u-foreign-cursor-names-v3/README.md), the lines are taken from the patch by `build-l1.sh`. Artifact `l1-cursor-names2` of "Build Windows measurement package", run 53011849763.

New against [the first one](../windows-l1-cursor-names-2026-12-31/README.md), which passed on Windows 10 and 11:

- The first process has to get a module, the right number and the right name itself. Before, two empty answers were equal too.
- The size of the image is compared.
- A color cursor of 252x252 with a name. Its image nearly fills the data that Wine shares, so Wine gives the image without the names there (`todo_wine`). Windows gives both.

Expected: each of the two programs ends with `81 tests executed`, `0 failures` and `exit 0`, and the last line is `END`. The number may differ by a few, the failures may not. A failure would name a file in the temporary folder of the user, so look at the result before it is published.

## Results

**Windows, 2026-12-31: passed.** Windows 10 (10.0.19045.6466) and Windows 11 (10.0.26300.10251), x86_64 and i686, each 81 tests, 0 failures, exit 0, complete. In all four:

| Cursor | Name of the module | Mask |
| --- | --- | --- |
| IDC_ARROW, IDC_HAND, IDC_SIZEWE | 6 characters | 32x32 |
| IDC_IBEAM | 6 characters | 32x64 |
| with a number, shared and not | 125 characters (x86_64), 123 (i686) | 32x64 |
| with a name | 45 characters | 32x64 |
| with a name, 252x252 in color | 45 characters | 252x252 |
| CreateCursor() | empty | 32x64 |

So Windows gives the image **and** the names of the large cursor to another process. Wine gives only the image there, that is the `todo_wine`.

Wine, 2026-12-31, Weston, x86_64 and i686: 0 failures with v3. With v2 there are 2, the cursor of 252x252 can't be read by the other process at all. Without the patch 14.
