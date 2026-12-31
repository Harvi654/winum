# The cursor and a menu don't wait for each other

Status: **trial**, waits for review. Not in patches/series. In step10. After [winewayland-cursor-clip](../winewayland-cursor-clip/README.md).

In plain words: Wine has a lock for its windows and one for the mouse. One thread held the first and waited for the second, another one held the second and waited for the first. Neither could go on, and the program stood still.

## The problem

Inventor, KDE, 2026-12-29: after opening the menu of the right mouse button for some time the program stands still, with the menu open. The processor is idle. Whether it was step8 or step9 isn't known any more **[?]**; here only step9 hangs.
[hang-report.py](../../../docs/wine-repro/winewayland-inventor/hang-report.py) on the program that hung:

    first thread   holds a mutex, count 2       waits for one in winewayland.so
    second thread  holds that one, count 0      waits for the first one
    10 more threads wait for the first one

menu-stress.exe hangs with step9 the same way, there with the names of the functions:

- the first thread: NtUserUpdateLayeredWindow, apply_window_pos (user lock), window_surface_flush, wayland_window_surface_flush, wayland_pointer_input_region_changed (wants the lock of the pointer)
- the thread of the Wayland events: pointer_handle_enter, wayland_set_cursor (lock of the pointer), get_icon_info, NtUserGetIconInfo (wants the user lock)

**Both sides that met are from our own patches of the last two days.** winewayland-cursor-clip (step8) made the flush take the lock of the pointer. win32u-layered-first-picture v1 (step9) made the flush come with the user lock held. The order of the locks in
wayland_set_cursor() is in Wine 11.23 too, but nothing met it there as far as we know.

## The fix

The picture of the cursor is asked for before the pointer is locked. And [v2 of win32u-layered-first-picture](../win32u-layered-first-picture-v2/README.md) doesn't flush during the change any more. Each of the two alone ends the hang, together they are safer.

The other places that hold the lock of the pointer were read: none of them asks win32u for something that takes the user lock.

## Validation

| Level | |
| --- | --- |
| L0 | the changed DLL builds here. The whole build is step10 |
| L2 | with v2 of win32u-layered-first-picture: on-screen 8 of 8, dialog-owner 13 of 13 (both x86_64 and i686), edge-drag 8 of 8 (two ways), drag-release 4 of 4, cursor-clip 24 of 24, dialog-owner stress without an error |
| L3 | [menu-stress.exe](../../../docs/wine-repro/winewayland-cursor-lock/README.md): step9 hangs after 0 to 4 rounds in every run, with both patches 1818 rounds without a hang. Shapes of the cursor in labwc and pictures of it in KWin are set as before |
| L4 | Inventor 2027 on step10, 2026-12-29, DirectX 12, KDE, AMD: no hang with fast clicking of the right mouse button nor in a longer session with a part and a static analysis (1.3 million elements). AutoCAD 2027 on step24, 2026-12-31: right |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- With the region of the window changed before every picture ("region"), step8 and step9's driver with v2 didn't hang either. So this patch isn't shown to be needed next to v2, it is there for the order of the locks.
