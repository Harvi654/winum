# An event of something else is taken for the answer of the compositor

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step36, not in patches/series. Needs [winewayland-quick-state-changes-v2](../winewayland-quick-state-changes-v2/README.md), and becomes a part of it when the series is tidied.

In plain words: the program maximizes its window, and an old message from Linux sets it back for a moment. Or a window that was just minimized comes back by itself.

## The problem

**R182 of the [review of step35](../../../docs/compatibility/review-step35.md).** Before the driver asks for another state it makes a mark, to know which configs are older. It makes the mark again if the answer to it came too early. That was decided by the number that wl_display_dispatch_queue_pending() returns. But libwayland handles the events of the display itself in the same call, and counts them too, for example "this number is free again" (delete_id).

**Measured** with [a library that lets such an event come in this moment](../../../docs/wine-repro/winewayland-config-order/README.md#an-event-of-something-else-r182): three marks for each request in place of one, and **three of 18 checks wrong.** After the third mark the driver gave up and didn't treat the waiting config as an old one. Without the library that wasn't seen.

## The fix

- The answer changes a counter of the window. Nobody else can change it while the lock of the window is held, so the driver looks at that one.
- A config that waits in the driver is older than the request in any case. It is treated so also if the answer came too early three times. With a pause of 100 ms that happens, and the same three checks were wrong; the first version of the test didn't see it, because its config didn't really wait.

Nothing waits, and no lock is new.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | Windows has no such thing |
| L2 | [with the other changes of step36](../../../docs/compatibility/review-step35.md#tests-of-step36) |
| L3 | [config-order](../../../docs/wine-repro/winewayland-config-order/README.md): 25 of 25, also with the other event and with a pause of 100 ms. 20 marks in place of 60 |
| L4 | waits |

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
