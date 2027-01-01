# Which locks of win32u are taken while the Wayland driver holds its own?

For [winewayland-window-info](../../candidates/winewayland-window-info/README.md), on top of build step6. TEST ONLY.

The patch counts in the TEB how often the thread holds win_data_mutex. If it takes the user lock, the lock of the surfaces or that of the displays then, the callers are printed, each place once. Run any test with it, then `lock-audit.py DIRECTORY LOG...`, where DIRECTORY has win32u.so and winewayland.so with symbols.

The user lock and the lock of the surfaces must not appear: other threads hold them and wait for the driver. That a test prints nothing only says that it didn't come to such a place.

Before the patch: 3 places with owner-stress.exe, the user lock in two of them. After it one, the displays in wayland_surface_get_rect_in_monitor().

## Version 2, both directions

For R166 of the [review of step30](../../../docs/compatibility/review-step30.md). winewayland-lock-audit-v2.patch is for the code of step31 and also prints which of these locks, the mutex of the driver and the one of a window surface are taken **while the lock of the displays is held**. CONTROL is printed once in each process that takes that lock, to show that it is noticed.

2027-01-01, x86_64: owner-stress, layered-target and user32 monitor in KWin, all-stress with changing monitors in Weston. **Nothing but CONTROL.** The order is always: driver, then displays, then the outputs of the driver. Nobody who holds the lock of the displays waits for a window.

The first draft counted in the TEB and named two places at the start of a program that don't hold that lock. With a variable of its own for each thread they were gone. Why the field of the TEB wasn't empty isn't known **[?]**.
