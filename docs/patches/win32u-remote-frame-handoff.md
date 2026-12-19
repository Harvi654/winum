# win32u remote frame handoff (experimental)

<!-- winum-test: l3-only: Wine internal owner-side Wayland GL surface cache and mapping have no Windows API counterpart. -->

The Start page briefly turns grey behind Open. On KDE Plasma 6 at 100%,
Wine ec0b75e with ANGLE GL and EmulateModeset for WebView2, Open 1/4/6
flashed. Same child HWND, 1920x854, different chain ID on all seven.
In those three the client address was reused with no intervening destroy
record, four updates and 49 process-wide restack commits during each gap.
The four clean Opens used a different client address with zero intervening
updates or restack commits. Address equality alone cannot prove identity.

| Open | Detach to select (ms) | Detach to swap request (ms) |
| --- | --- | --- |
| 1, 4, 6 | 358, 286, 309 | 358, 285, 309 |
| 2, 3, 5, 7 | 2, 3, 3, 3 | 2, 2, 2, 3 |

The remote-order patch calls detach when use_window_client_surface caches
a drawable. That immediately unmaps the container. Selection waits for
the next owner presentation. Test retaining the previous mapping across
cache reuse. A weak entry under surfaces_lock is removed on presentation
or detach. Invalidation checks visibility and root. Geometry updates can
retire the previous mapping. No additional cross-process wait under the
Wayland mutex. No change to release of the D3DKMT slots.

## Validation

| Level | Evidence |
| --- | --- |
| Reference | Windows 10 visible-child on both widths displayed green then blue on resize. No Windows timing assertion for a Wine cache. |
| L0 | 2026-12-19, d13a6ba, [run 50543201010](https://github.com/Harvi654/winum/actions/runs/50543201010). Package, baseline and candidate builds succeeded. |
| L2 | [Comparison](https://github.com/Harvi654/winum/actions/runs/50543201010/job/155974766811) exited 0 on both backends. X11 had 58 units and zero regressions. KWin had six units and zero classified regressions. Four advisory user32 win/msg units failed to finish on both sides across both widths. Two changes were classified as known flaky. |
| Local | Applied with fuzz zero. Extracted helper checks with synthetic callbacks under ASan/UBSan covered reuse, shared expiry, hide, reparent and failed timer setup. |
| L3 | d13a6ba, KDE Plasma 6. All seven same-size chain changes returned. The checker found zero gaps of 100 ms or more and exited 0. No command strip top-level requests. |
| L4 (targeted) | AutoCAD Start Open/Cancel flashed on 3 of 7 attempts with ec0b75e and 0 of 7 with d13a6ba. A new drawing and return to Start worked. This covers the WebView2 ANGLE GL trial with EmulateModeset. Default Vulkan and the other consumers remain unverified. |

Run the checker on a saved flash trial with the log directory as argument.
Exit 1 means a gap of at least 100 ms, 2 incomplete and 0 no long gap.
A swap return does not prove display. Preserve the baseline log locally.

The 500 ms fallback is an experimental choice based on the longest gap.
It starts with the first retirement per root. Late arrivals share its
remaining time. Dispatch can be delayed by a busy or filtered message loop.
Check stale timer delivery, a producer that disappears, resize and true
teardown before review. No upstream submission or promotion. The Cancel
activation discrepancy and occasional slow shutdown remain independent.

## History

v1 on the Cancel collection, base 144ea4e5aedb584794ced4f9b818ab5baf76158a.
