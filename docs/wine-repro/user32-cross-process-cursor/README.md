# Cross-process GetIconInfo measurement

A creates a private monochrome cursor and starts B with its numeric
handle. A keeps the cursor alive until B exits. B calls GetIconInfo on
the foreign live handle and its own private cursor. The output records
the API result, last error on failure, icon flag, hotspot, and mask
dimensions and checksums on success. The mask scan uses top-down DIB
rows and excludes row padding. A and B use identical cursor data.
Neither process sets the displayed cursor.

Build `measure.list` with `build-measure-bundle.yml`. Verify
`SHA256SUMS`, then transfer the bundle to a fresh directory in the
offline Windows VM and run `run-measure.bat`. The two text results and
`exitcodes.txt` are sufficient. An API rejection for B's foreign handle
is a measurement. Exit 2 signals an incomplete run, such as a failed
local control, mask read, or helper launch.

For Wine, run both executables under the same build and in a fresh prefix.
Compare the three labels in each text result.

The [reference and baseline](../winewayland-webview2/TEST-PLAN.md#windows-and-wine-reference-2026-12-10)
supplied the L1 expectations. [Cursor v4](https://github.com/Harvi654/winum/blob/144ea4e5aedb584794ced4f9b818ab5baf76158a/docs/patches/win32u-cursor-foreign-process.md) passed Windows L1 and
paired CI. This probe measures lookup only.
