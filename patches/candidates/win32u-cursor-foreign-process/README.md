# Foreign static cursor candidate, v4

The [patch page](../../../docs/patches/win32u-cursor-foreign-process.md)
records the measured evidence and scope. Apply the series to Wine 11.23
with `--fuzz=0`. The user32 test command is
`user32_test-ARCH.exe cursoricon foreign-only`. The trial's paired jobs
run the same strict test on both sides, with the fix on the series side.

Windows L1, paired user32/win32u CI and the KDE Wayland and X11 cursor
checks are complete. [Collection commit 144ea4e](https://github.com/Harvi654/winum/blob/144ea4e5aedb584794ced4f9b818ab5baf76158a/docs/patches/win32u-cursor-foreign-process.md) includes the
release-relative patch after z-order v3. Use that version for the collection
because its generated protocol files account for the earlier token change.
