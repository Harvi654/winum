# All 64 bits of a keyed mutex key

Status: approved as a candidate by the second review. Not in patches/series. Applies after
[server-keyed-mutex-handle-owner-v2](../server-keyed-mutex-handle-owner-v2/README.md).

In plain words: the lock has a number as its key. Wine compared only the
lower half of that number, so two different keys could open the same lock.

Windows 10 and 11 compare the full key when a mutex is created, released and
acquired, and for a waiter
([key.c](../../../docs/wine-repro/win32u-keyed-mutex-owner-exit/key.c)). The
server stored 64 bits, but two requests and two client helpers passed 32. No
program is known to have failed because of it.

| Level | State, 2026-12-25 |
| --- | --- |
| L0 | applies without fuzz, local build |
| L1 | values measured. The Wine test (test_keyed_mutex_key) passed on Windows 10 and 11, both architectures |
| L2 | win32u d3dkmt test: 0 failures, both architectures, container |
| L3 | key.c prints exactly the Windows output |
| L4 | as a part of step24: Inventor 2027 (DirectX 12) and AutoCAD 2027, KDE, AMD, 2026-12-31, both right (the maintainer). The case of this patch wasn't tried on purpose |
| L5 | open |

d3dkmt_sync_wait also has a 32-bit fence_value. That is not measured and not
changed here.
