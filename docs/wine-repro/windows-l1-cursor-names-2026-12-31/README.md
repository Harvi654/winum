# Windows: the user32 test for the names of a foreign cursor

A few seconds, no network, no window, nothing is changed. Run `run-l1.bat` in the offline VM and send `result-l1.txt`.

It is the test of [win32u-foreign-cursor-names-v2](../../../patches/candidates/win32u-foreign-cursor-names-v2/README.md), the lines are taken from the patch by `build-l1.sh`. Artifact `l1-cursor-names` of "Build Windows measurement package", run 53003404706.

Expected: each of the two programs ends with `50 tests executed`, `0 failures` and `exit 0`, and the last line is `END`. A failure would name a file in the temporary folder of the user, so look at the result before it is published.

## Results

Not run yet. Wine with the patch: 0 failures, x86_64 and i686. Vanilla Wine 11.23: 14 failures (i686).
