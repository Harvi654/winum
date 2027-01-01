# L1: what a command makes of a minimized window

The function `test_restore_maximized()` that [win32u-minimized-commands](../../../patches/candidates/win32u-minimized-commands/README.md) adds to `dlls/user32/tests/win.c`, as an own program. Commit to test: the one that the artifact `l1-minimized` of "Build Windows measurement package" was built from.

[run-l1.bat](build-l1.sh) runs both architectures, half a minute. No clicks, no network, no change of the resolution. Wanted: `0 failures` twice and `END`. Result file: `result-l1-minimized.txt`.

The expected values come from [minimized-commands](../win32u-minimized-commands/README.md#windows), Windows 10 and 11.

## Also in it: a measurement

[layered-change](../win32u-layered-format/README.md#three-changes-at-once) with the word "screen". A magenta window with a red, green and blue one in front gets another region, transparency and size. It prints what differs from what we expect. It wasn't known for Windows before.

## Result

2027-01-01, in the maintainer's VM, from run 53214138153:

| | Windows 10, 19045.6466 | Windows 11, 26300.10251 |
| --- | --- | --- |
| minimized-test x86_64 | 239 tests, 0 failures | 239 tests, 0 failures |
| minimized-test i686 | 239 tests, 0 failures | 239 tests, 0 failures |
| layered-change x86_64 and i686 | 13 of 13 as expected | 13 of 13 as expected |

[Windows 10](result-windows10.txt), [Windows 11](result-windows11.txt). **L1 is reached.**
