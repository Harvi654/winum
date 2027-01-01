# A program ends when the mode of the screen changes while it draws

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step29, not in patches/series.

**Since step31 [win32u-scaled-surface-target-v2](../win32u-scaled-surface-target-v2/README.md) takes its place.** This version stays as it is.

In plain words: if the screen has another resolution or scale than the program believes, Wine draws into a picture of the program's size and copies it into a second one of the real size. When the resolution changed, one part of Wine threw the second picture away while another part was still copying into it. The program was closed at once.

## The problem

Found by the [paired tests of Wine](../../../docs/compatibility/review-step26.md#l2-the-tests-of-wine): dxgi sometimes ended early with exit code 1, with the released patches and with the consolidated series. The log says

    err:waylanddrv:wayland_read_events_thread Failed to read events from the compositor, terminating process

which looks as if the connection to the compositor was lost. It wasn't. `trace+seh` has an access violation in that thread just before, and its handler ends the call as if reading had failed.

create_window_surface() gives an existing scaled surface a new target with scaled_surface_set_target(), and that releases the old target, which frees its wayland_buffer_queue. Meanwhile window_surface_flush() of another thread holds the lock of the scaled surface and is in scaled_surface_flush(), which uses the target. set_target didn't take the lock.

The thread that flushes needs not be the one of the window: a thread that waits for messages flushes all windows of the process, and the thread that reads the events of Wayland flushes when the compositor configures a window.

**It is a fault of Wine 11.23**, in code that none of our patches touches.

**[?]** That a user meets it: a game or a full screen program that changes the mode, or a window that moves to a monitor with another scale. Nobody has reported it. Whether AutoCAD's exit code 96 has anything to do with it isn't known.

## The fix

scaled_surface_set_target() takes the lock of the scaled surface while it replaces the target. The old target is released after that.

There is no new order of locks: nothing else is locked while this one is held, and window_surface_set_clip() and window_surface_flush() already hold it when they use the target.

Not changed: get_driver_window_surface() gives the target without a lock, to the thread that is replacing the surface. Two threads that replace the surface of one window at the same time could still meet there. **[?]** Read in the source, not measured.

## How it was found

gdb was attached to dxgi_test.exe, and stopped at the SIGSEGV of the thread that reads the events. The return addresses on its stack, in our own build, read

    wl_proxy_set_queue           libwayland-client
    (the flush of winewayland.drv, which makes a wl_buffer)
    window_surface_flush         win32u/dce.c
    scaled_surface_flush         win32u/dce.c
    window_surface_flush         win32u/dce.c
    expose_window_surface        win32u/window.c
    xdg_surface_handle_configure winewayland.drv/wayland_surface.c
    waylanddrv_unix_read_events

Then [mode-flush.c](../../../docs/wine-repro/win32u-scaled-surface/README.md) was written, which meets the fault every time in KWin and Weston.

## Validation

| Level | |
| --- | --- |
| L0 | applies to Wine 11.23 and to the consolidated series, --fuzz=0. Builds here, both architectures. The full build is step29, run 53154279194, both architectures |
| L1 | the surfaces are inside Wine. What a program sees is that it ends, and mode-flush came to its end on Windows 10, x86_64 and i686, with 765 and 750 changes of the mode. Windows 11 in the VM refused the changes. [It isn't to be repeated](../../../docs/wine-repro/windows-measure-toolbar-modes-2027-01-01/README.md#results) |
| L2 | here, KWin 5.27: dxgi comes to its end in 12 of 12 runs, 6 of them with a driver that prints more. Without it about half of the runs ended early, and Wine 11.23 ended early in 1 of 2, the other one ran out of time. user32 win and msg and win32u d3dkmt: no new failures. In KWin 6.8.4, [run 53154279095](../../../docs/compatibility/review-step26.md#the-third-run-wayland-only): with the series dxgi comes to its end in both architectures, the released build with this patch runs out of time |
| L3 | mode-flush: without it 10 of 10 runs ended early in KWin and Weston, 4 of them vanilla Wine. With it 7 of 7 are right |
| L4 | step30, 2027-01-01, the maintainer: Inventor 2027 with DirectX 12 and 11 and AutoCAD 2027 all right, so nothing broke. **It does not confirm the fix:** at scale 1 and without a change of the mode there is no scaled surface, so this code isn't used |

<!-- winum-test: l3-only: a race inside Wine between two threads and a surface that Windows doesn't have, the test is mode-flush -->
