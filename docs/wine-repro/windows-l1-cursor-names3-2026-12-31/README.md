# Windows: the user32 test for the names of a foreign cursor, third version

A few seconds, no network, no window, nothing is changed. Run `run-l1.bat` in the offline VM and send `result-l1.txt`.

It is the test of [win32u-foreign-cursor-names-v4](../../../patches/candidates/win32u-foreign-cursor-names-v4/README.md), the lines are taken from the patch by `build-l1.sh`. Artifact `l1-cursor-names3` of "Build Windows measurement package".

New against [the second one](../windows-l1-cursor-names2-2026-12-31/README.md), which passed on Windows 10 and 11:

- A cursor with a name of 255 characters. The other process gets it whole.
- **243 color cursors of 64x64 at the same time.** The other process gets the image of each. In Wine the names took the room of six of them.
- The result of GetObjectW() and the size of the mask are checked, 32x64, 252x252 and 64x64. The last one wasn't measured before.
- The names of the cursor of 252x252 are no `todo_wine` anymore.

Expected: each of the two programs ends with `119 tests executed`, `0 failures` and `exit 0`, and the last line is `END`. The number may differ by a few, the failures may not. A failure would name a file in the temporary folder of the user, so look at the result before it is published.

## Results

**Windows 10 (19045.6466) and Windows 11 (26300.10251), 2027-01-01: 118 of 119 checks passed, one failed,** the same one in x86_64 and i686 of both. [Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt).

- **Failed:** the cursor with a name of 255 characters. GetIconInfoExW() returned 130, the first ones, already in the process of the cursor. The output isn't cut by the test, it would end with dots then. The other process got the same 130. Our expected value was wrong, see [the next test](../windows-l1-cursor-names4-2027-01-01/README.md).
- **Passed:** all 243 color cursors in the other process, the names of the cursor of 252x252, and the sizes of the masks, 32x64, 252x252 and 64x64.

Wine, 2026-12-31, Weston, x86_64 and i686: 119 tests, 0 failures with v4.
