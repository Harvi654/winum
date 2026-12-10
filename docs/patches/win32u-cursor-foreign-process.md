# Read a live foreign static cursor

<!-- winum-test: l1 -->

Windows 10 measured `GetIconInfo` success for a private monochrome
cursor in a second same-bitness process, with hotspot 7,13 and matching
32-by-64 AND/XOR mask checksums 2156d97e and 2cd3e08f. Wine 11.23-2
returned 1402 on x86_64 and i686. Both local controls succeeded.
The separate AutoCAD v3 trace reports 80 foreign icon-handle warnings
and 38 Wayland buffer lookup errors.
[Windows and Wine measurements](https://github.com/Harvi654/winum/blob/0aec6e8/docs/wine-repro/winewayland-webview2/TEST-PLAN.md#windows-and-wine-reference-2026-12-10)

Wine master `f62d10f7ac5acc5ec38615f9b5eae47ed2218a5a` still has the
same relevant cursor lookup as 11.23. The inspected commit history and
WineHQ Bugzilla summary searches for GetIconInfo and cursor/other
process did not identify a matching fix. These searches are bounded.

V1 publishes a copy of static cursor bitmap data to the server, keyed
by the full typed USER handle and its desktop. The owner alone can
publish it. The server discards it at handle destruction or owner exit.
Readers get new local GDI bitmaps. Bounds cap the resource cost. The
foreign path covers static cursor image information. Foreign icons and
animated cursors are not published. GetIconInfo on those foreign handles
still fails in Wine; their Windows behavior was not measured here.
`NtUserSetCursor` still returns 0 when its previous cursor is owned by a
different process. That Windows behavior also remains unmeasured.
Foreign resource names and other cursor APIs are outside this scope.

Apply this patch after existing server protocol changes (including the
token-integrity patch in the release series). Keep the generated protocol
files in series order and increase `SERVER_PROTOCOL_VERSION` once per
protocol change. Regenerate the later patch's declarations and version
against its actual predecessor if another protocol change is inserted.


## Validation

| Level | Result |
| --- | --- |
| L0 | Trial v2 passed. The first run failed to compile because cursoricon.c did not include ntstatus.h. V2 adds that include. V3 changes test assertions only. [Trial build](https://github.com/Harvi654/winum/actions/runs/48450161596) |
| L1 | Passed on the maintainer's offline Windows 10 VM on 2026-12-10, using the strict `cursoricon foreign-only` test from the v2 trial. Both x86_64 and i686 exited 0. Each had summaries of 20 and 13 executed checks, with zero failures, todos, flaky checks or skips. [Test executable build](https://github.com/Harvi654/winum/actions/runs/48450152084) |
| L2 | V2: the strict foreign test fails with 1402 on vanilla and passes with the candidate on both architectures. The existing foreign color cursor assertions succeed on the candidate and still have todo_wine, so the comparator reports failures. V3 removes those markers on the candidate side. The V3 rerun stopped while applying the test patch in the series job. The trial applies the regression test before promoting the older assertions in the same file. V4 has identical assertions and runtime code. A correctly ordered paired run is required. [V2 paired CI](https://github.com/Harvi654/winum/actions/runs/48450152065) · [Corrected paired CI](https://github.com/Harvi654/winum/actions/runs/48465046076) |
| Cross review | Claude reviewed v3, with no P1 or P2 findings. V4 addresses P3 only through the patch header, documentation and test comment. [Review](https://github.com/Harvi654/winum/commit/8b629a7) |
| L4 Wayland, AutoCAD Start Page | Passed on KDE Plasma 6 with trial 48450161596. Cursor visible with arrow and hand over Recent items. Click opened a drawing and Search accepted text. `Failed to get icon info` 38 → 0, `from other process` 80 → 6. [AutoCAD record](https://github.com/Harvi654/winum/commit/5845683) |
| L4 Wayland, Inventor Home | Passed on the same trial. Cursor visible, changed shape and clicks reached the page. Zero failed icon-info lookups and 20 foreign-handle warnings. [Inventor record](https://github.com/Harvi654/winum/commit/1d40d91) |
| L4 X11, AutoCAD | Passed with the same trial. Usual cursor behavior matched the control. Zero cursor errors and 12 foreign-handle warnings. [X11 record](https://github.com/Harvi654/winum/commit/1d40d91) |

The initial standalone MEASURE supplies the expected values for the
strict test. L1 validates those assertions on Windows. The candidate's
behavior on Wine is assessed separately by the paired runs.

Release handoff: the `topic/winum-11.23-2` collection at `68d1f20`
already ends with the z-order patch. Append the cursor patch after it,
keeping the existing order. The cursor patch regenerated over that
collection advances the server protocol from 989 to 990. The combined
source applied with `--fuzz=0`; verify against the current collection
head at integration.
