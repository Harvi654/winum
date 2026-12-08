# Present worker lifetime and teardown (win32u-vulkan-offscreen-present-wait v6)

L3 sequence tests for the present worker of
[`win32u-vulkan-offscreen-present-wait`](../../patches/candidates/win32u-vulkan-offscreen-present-wait/README.md),
written for the two blockers of the v5 cross review
(`cross-review-v5-2026-12-08.md`): a swap chain destroyed while the
worker's wait on it times out, and the worker's shutdown.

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
    second thread, and the main thread ends with `ExitThread(42)` while
    the device is still alive;
  - `life.exe <n>`: one device, a background thread presenting
    continuously to a second child window's swap chain, while the main
    thread creates, presents 3-7 times and destroys a swap chain `n`
    times, destroying it right after its last present;
  - `life.exe exit <ms>`: as before with the background thread, then
    hands the background swap chain and the device to `detach.dll` and
    calls `ExitProcess(7)` after `<ms>`; `detach.dll` destroys them in
    its `DLL_PROCESS_DETACH`.
- `present-worker-detach.c` (`detach.dll`), built with
  `x86_64-w64-mingw32-gcc -shared -O1 -I<wine>/include/wine -o detach.dll present-worker-detach.c`.

Run with `WINE_LOCAL_HACK_CPU=1` (and `WINE_LOCAL_HACK_HOLD=1` for the
last case), `WINEDEBUG=-all,+vulkan`, from `C:\`.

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
