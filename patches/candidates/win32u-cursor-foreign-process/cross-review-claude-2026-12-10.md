# Cross review: win32u-cursor-foreign-process v3 (Claude, 2026-12-10)

Reviewer: Claude (Opus 5.5), not the author (the candidate was written
with Codex). Read in full: the patch at `88d52f0`
(`win32u-cursor-foreign-process.patch`, 671 lines: the user32 test,
`dlls/win32u/cursoricon.c`, `server/protocol.def`, `server/user.c`,
`server/process.[ch]` and the generated protocol files), this
directory's README and series. Compared with the Wine 11.23 sources of
`dlls/win32u/cursoricon.c`, `server/user.c`, `server/queue.c` and
`dlls/winewayland.drv/wayland_pointer.c`. Not run here; the CI results
are the author's (L0, L1 on Windows, L2 run 48450152065 and the rerun
48461484133).

## Verdict

No P1 or P2 finding. The change does what the measurement asks for
(GetIconInfo on a live static cursor of another process on the same
desktop returns caller-owned bitmaps with the owner's hotspot) and is
the path winewayland uses: `wayland_pointer_update_cursor_buffer()` ->
`get_icon_info()` -> `NtUserGetIconInfo()`, the source of the 38
`Failed to get icon info for cursor` errors over AutoCAD's Start page.
It can go into the series after the L2 rerun and the maintainer's L4.

## What was checked

- **Single publication.** `NtUserSetCursorIconData()` refuses an already
  initialised object ("already initialized"), so a handle is published
  at most once and the snapshot cannot go stale; `set_cursor_data`
  additionally refuses a handle whose server object is not the client
  marker `(void *)-1`.
- **Server object slot.** Client-owned icon handles store `(void *)-1`
  in `server_objects`; the only server reader that cares about icons,
  `set_cursor` in `queue.c`, tests for non-NULL, which a snapshot
  pointer still is. `free_user_entry()` takes the snapshot out of the
  slot before freeing; `free_user_handle()` (windows, hooks) clears the
  slot itself and never reaches an icon with a snapshot.
- **Lifetime and accounting.** Snapshots are freed with their entry:
  by `free_user_handle` from the owner, or by
  `free_process_user_handles()` at process exit, while the owner
  process still exists, so `data->owner` is valid for the accounting.
  The new owner check in `free_user_handle` cannot break a caller: the
  client never sends a free for a foreign icon (`get_icon_ptr` refuses
  it). The desktop reference is released on both paths.
- **Handle reuse.** Both requests compare the full handle
  (`entry_to_handle(entry) != req->handle`), so a recycled index with a
  new generation is not confused with the old cursor.
- **Reply size loop.** First call without a buffer gets
  `STATUS_BUFFER_TOO_SMALL` and the size, then one sized call; sizes and
  the layout (`sizeof(*data) + mask + color == size`) are checked before
  `NtGdiCreateBitmap`, so a short or hostile snapshot cannot overrun.
- **Limits.** 256 KiB per cursor, 4 MiB per process, 32 MiB in total;
  over the limit the publication fails silently and the lookup behaves
  as before (`ERROR_INVALID_CURSOR_HANDLE`).
- **Locking.** `publish_cursor_data()` calls GDI and the server while the
  cursor object is held, as `NtUserGetIconInfo()` already does with
  `copy_bitmap()`.
- **Test.** Expected values (hotspot 7,13, 32x64 mask, AND `2156d97e`,
  XOR `2cd3e08f`) are the author's Windows 10 measurement; the test
  fails on vanilla 11.23 with 1402 and passes with the patch (L2). The
  three older `callback_child` assertions lose `todo_wine` because they
  pass now; that is the same behaviour, not a weaker test.

## P3 (no blocker)

1. AGENTS.md asks for one DLL; this touches win32u and wineserver. The
   header should say in one sentence why: the cursor's bitmaps live in
   the owner's process, and only the server can hand them to another
   process.
2. Scope to record on the patch page: icons (`is_icon`) and animated
   cursors are not published, so GetIconInfo on a foreign icon or
   animated cursor still fails where Windows succeeds (not measured);
   `NtUserSetCursor` still returns 0 as the previous cursor when that
   cursor belongs to another process (`get_icon_ptr` at its end) -
   unmeasured on Windows, a possible follow-up.
3. The `foreign-only` test mode is useful for the L1 bundle; mention it
   in the test's comment so a Wine reader knows why it exists.
4. `SERVER_PROTOCOL_VERSION` 988 -> 989: if another protocol change
   enters the series later, the two must be ordered and the number
   raised once per change.

## For L4

AutoCAD Start page and Inventor Home on KDE Plasma 6 Wayland: the cursor
stays visible and takes the page's shapes (arrow, I-beam over text,
hand over links); the counts of `icon handle ... from other process`
and `Failed to get icon info` go down (the warning can remain from
`NtUserSetCursor`, see P3.2). X11 the same movement as a regression
check.
