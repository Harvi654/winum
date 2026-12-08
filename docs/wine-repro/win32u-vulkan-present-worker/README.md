# Present worker lifetime and teardown (win32u-vulkan-offscreen-present-wait v6, v7)

L3 sequence tests for the present worker of
[`win32u-vulkan-offscreen-present-wait`](../../patches/candidates/win32u-vulkan-offscreen-present-wait/README.md),
written for the two blockers of the v5 cross review
(`cross-review-v5-2026-12-08.md`): a swap chain destroyed while the
worker's wait on it times out, and the worker's shutdown; v7 adds the
cases of the v6 review (`cross-review-v6-2026-12-08.md`): the exit code
when the application's last thread ends with `ExitThread`, and
`ExitProcess` while the worker holds the surfaces lock inside its copy.

They run on a machine without a GPU: Mesa's lavapipe under Xvfb. CPU
devices never use the worker in the patch, and that lavapipe has no
present wait, so the runs need the debug patch
[`patches/debug/win32u-vulkan-present-worker-fake-wait.patch`](../../../patches/debug/win32u-vulkan-present-worker-fake-wait.patch)
on top of the candidate: it lets the CPU device use the worker and
replaces the host wait with a fake one (1.5 ms, `VK_TIMEOUT` two times in
three), fills freed swap chains with `0xcc`, and counts the transitions
below. What it cannot show: the host's real present wait and the copy
on a GPU; those are the maintainer's L4.

## Programs

- `present-worker-life.c` (`life.exe`), built with
  `x86_64-w64-mingw32-gcc -O1 -I<wine>/include/wine -o life.exe present-worker-life.c`:
  - no argument: creates a device and a FIFO swap chain on a child
    window, presents, destroys both, twice; then a third device, a
    second thread (not with `NO_OTHER=1`, so the main thread is the
    application's last), and the main thread ends with `ExitThread(42)`
    while the device is still alive;
  - `life.exe <n>`: one device, a background thread presenting
    continuously to a second child window's swap chain, while the main
    thread creates, presents 3-7 times and destroys a swap chain `n`
    times, destroying it right after its last present;
  - `life.exe exit <ms>`: as before with the background thread, then
    hands the background swap chain and the device to `detach.dll` and
    calls `ExitProcess(7)` after `<ms>`; `detach.dll` destroys them in
    its `DLL_PROCESS_DETACH` and then calls `DestroyWindow` on the second
    child window, which takes the surfaces lock.
- `present-worker-detach.c` (`detach.dll`), built with
  `x86_64-w64-mingw32-gcc -shared -O1 -I<wine>/include/wine -o detach.dll present-worker-detach.c`.

Run with `WINE_LOCAL_HACK_CPU=1`, `WINEDEBUG=-all,+vulkan` (v7: also
`warn+win`), from `C:\`. With the v7 debug patch,
`WINE_LOCAL_HACK_HOLD=300` makes the worker sleep 300 ms inside its
copy, under the surfaces lock, and `WINE_LOCAL_HACK_HOLD2=1` 300 ms
under its own lock after each request, so that `ExitProcess` ends it
holding that lock. (The v6 debug patch's `WINE_LOCAL_HACK_HOLD=1` held
the worker lock 20 ms.)

## Results (2026-12-08, v7 + debug patch, same setup as below)

| Case | Result |
| --- | --- |
| no argument, `NO_OTHER=1` (5 runs) | exit code 42 every time: the worker ended last (`users 1, last thread 1`) and exited with the code of the main thread, which ended before it; v6 ended with 0 here |
| no argument, with the second thread (3 runs) | exit code 0, the code of the second thread, which ends last - as without the worker |
| `life.exe 1500`, three runs | no crash with freed swap chains poisoned, 11 s each; 6600 fake waits, 4411 timeouts per run |
| `life.exe exit 350..1850` with `WINE_LOCAL_HACK_HOLD=300` (6 runs, plus 10 runs at 300..1200) | exit code 7 every time, no hang, the process ended 80-300 ms after `ExitProcess`; the worker was ended inside the copy holding the surfaces lock (`hack holding surfaces lock`); winevulkan's destroys in `DLL_PROCESS_DETACH` returned at once (`process exiting, not destroying`, twice), and `DestroyWindow` found the lock owned by the ended thread, took it over (`a thread ended holding the surfaces lock`) and returned TRUE |
| `life.exe exit 350..1850` with `WINE_LOCAL_HACK_HOLD2=1` (6 runs) | exit code 7 every time, no hang; the worker was ended holding its own lock, and nothing at exit took that lock any more (no `EOWNERDEAD`), as the v7 exit protocol intends |

The local machine cannot run the whole `vulkan-1` test: Mesa's X11
presentation on this Xvfb never finishes destroying a swap chain after
`VK_SUBOPTIMAL_KHR` in the existing `test_win32_surface`, with and
without the candidate (the same hang with the vanilla winum-11.23-1
win32u and winevulkan, 2026-12-08). The CI runners of the paired L2 do
not show it.

## Results (2026-12-08, v6 + debug patch, wow64 build of the winum-11.23-1 source, Mesa 25.2 lavapipe, Xvfb)

| Case | Result |
| --- | --- |
| no argument | 3 worker starts; 2 ends with `users 0` after the device was destroyed, 1 end with `users 1` as the last thread after the application's threads had ended; the process ended 2.2 s after start (no hang) |
| `life.exe 1500`, three runs | no crash with freed swap chains poisoned; 6600 fake waits, 4411 timeouts per run; a destroy waited for the worker on its swap chain 863-963 times, and a wait timed out on a swap chain being destroyed while another swap chain was queued 355-385 times per run - the transition of the v5 review's P1, where v5 queued the freed swap chain again |
| `life.exe exit 300..311` (12 runs) | exit code 7 every time; the destroy in `DLL_PROCESS_DETACH` found the ended worker on its swap chain, saw its thread gone after one 50 ms wait and finished in 50-51 ms (`present worker thread ended`) |
| `life.exe exit 300..305` with `WINE_LOCAL_HACK_HOLD=1` (6 runs) | exit code 7 every time; the worker was ended holding its lock, the destroy took the lock over (`EOWNERDEAD`, robust mutex) and finished in 0-1 ms |

The first local attempt also injected Wine's present ids into the
lavapipe host, which has no `VK_KHR_present_id`, and crashed in its
present; the debug patch therefore skips the injection. The patch
injects ids only into hosts where it enabled `presentId`.
