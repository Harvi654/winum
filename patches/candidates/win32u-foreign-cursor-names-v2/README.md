# The names of a cursor of another process, version 2

Status: **trial**, waits for L1 of its test and for review. Not in patches/series, in step21. Applies after [win32u-cursor-foreign-process](../../../docs/patches/win32u-cursor-foreign-process.md).

The code is the one of [version 1](../win32u-foreign-cursor-names/README.md), which is in step19 and step20. That page has the problem, the fix and what is open. New is a test in user32, `test_foreign_cursor_names()` in cursoricon.c.

A second process asks for the names of eight cursors: four of the system, one of comctl32 with a number, shared and not shared, one with a name, and one made by CreateCursor(). It has to get what the first process gets. The names themselves aren't compared, because Windows gives no path for the module of a system cursor and Wine does.

## Validation

| Level | |
| --- | --- |
| L0 | applies on step18 with --fuzz=0 and builds here, x86_64 |
| L1 | cursor-names was run on Windows 10 and 11, see version 1. **The test itself has to be run there**, [package](../../../docs/wine-repro/windows-l1-cursor-names-2026-12-31/README.md) |
| L2 | user32 cursoricon, x86_64, Weston: 14 failures in vanilla Wine 11.23, all in the new test, and none with the patch. The new test alone also as i686: 14, and none |
| L3 | as version 1 |
| L4 | as version 1: Inventor with step19 and step20, AutoCAD with step20 |

<!-- winum-test: l3-only: until the test has run on Windows, then l1 -->
