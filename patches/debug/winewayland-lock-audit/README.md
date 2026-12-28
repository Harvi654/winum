# Which locks of win32u are taken while the Wayland driver holds its own?

For [winewayland-window-info](../../candidates/winewayland-window-info/README.md), on top of build step6. TEST ONLY.

The patch counts in the TEB how often the thread holds win_data_mutex. If it takes the user lock, the lock of the surfaces or that of the displays then, the callers are printed, each place once. Run any test with it, then `lock-audit.py DIRECTORY LOG...`, where DIRECTORY has win32u.so and winewayland.so with symbols.

The user lock and the lock of the surfaces must not appear: other threads hold them and wait for the driver. That a test prints nothing only says that it didn't come to such a place.

Before the patch: 3 places with owner-stress.exe, the user lock in two of them. After it one, the displays in wayland_surface_get_rect_in_monitor().
