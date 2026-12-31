# Windows: the user32 test for the names of a foreign cursor

A few seconds, no network, no window, nothing is changed. Run `run-l1.bat` in the offline VM and send `result-l1.txt`.

It is the test of [win32u-foreign-cursor-names-v2](../../../patches/candidates/win32u-foreign-cursor-names-v2/README.md), the lines are taken from the patch by `build-l1.sh`. Artifact `l1-cursor-names` of "Build Windows measurement package", run 53003404706.

A newer test, with the size of the image and a cursor of 252x252, is [here](../windows-l1-cursor-names2-2026-12-31/README.md).

Expected: each of the two programs ends with `50 tests executed`, `0 failures` and `exit 0`, and the last line is `END`. A failure would name a file in the temporary folder of the user, so look at the result before it is published.

## Results

**Windows 10 (10.0.19045.6466) and Windows 11 (10.0.26300.10251), 2026-12-31: 50 tests, 0 failures, x86_64 and i686,** [10](result-windows10.txt), [11](result-windows11.txt). Another process gets the same names.

Wine with the patch: 0 failures, x86_64 and i686. Vanilla Wine 11.23: 14 failures (i686).
