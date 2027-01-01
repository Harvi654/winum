# Two changes of the state at once, and the second is lost, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step35, in place of [version 1](../winewayland-quick-state-changes/README.md), which stays as it is in step34, not in patches/series.

The problem and the way to correct it are described with version 1. What is different is how the mark is set that tells an old answer from a new one.

## What is different

**R175 of the [review of step34](../../../docs/compatibility/review-step34.md).** The driver asks the compositor to call back (wl_display.sync), and a config from before that call is an old one. Version 1 gave the callback its listener a moment after it was made. If the event thread handled the answer in that moment, libwayland dropped it. Then the driver waited for it for ever, and took **every** config after it for an old one.

**Measured** with a [small compositor and a pause in exactly this moment](../../../docs/wine-repro/winewayland-config-order/README.md): of 17 steps 7 were wrong, among them "the user takes it back" and "the user wants the minimized window back". Without the pause the fault wasn't seen once.

Now the callback starts in a queue of its own that only this thread handles. It gets the listener there and is moved to the queue of the event thread then. If the answer was already there it is handled at once, but then its place among the configs isn't known any more, so the driver asks again, three times at most.

**R178.** The config that waits for the window was marked as an old one before it was sure that the request could be marked. Now that is the last thing (source, a failing malloc() wasn't made to happen).

**Found on the way:** a config for a minimized window is only acknowledged. What it says now also counts as the state that was asked for last (source).

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | as version 1 |
| L2 | [all seven changes of step35 together](../../../docs/compatibility/review-step34.md#tests-of-step35) |
| L3 | 17 of 17 in [config-order](../../../docs/wine-repro/winewayland-config-order/README.md) without a pause (5 runs) and with 100 ms (3 runs). With 20 ms 16 or 17, [a gap that stays](../../../docs/wine-repro/winewayland-config-order/README.md#a-gap-that-stays). Version 1 without a pause: 14, with 100 ms: 10 |
| L4 | waits |

## Open

- [A gap that stays](../../../docs/wine-repro/winewayland-config-order/README.md#a-gap-that-stays), between the mark and the request. Only seen with a pause made there.
- After three answers that came too early nothing is marked, and the driver does as Wine 11.23. Not seen.
- **The mark tells only what is surely old.** A config that was sent after the mark may still be for something else, and not the answer. If the compositor answers later and with the state of the moment of the request, the window is maximized again for a moment. In the end it is a normal one again, **but it keeps the large size,** [case 4](../../../docs/wine-repro/winewayland-config-order/README.md). Nothing in xdg-shell says to which request a config belongs. The size is lost for the reason of [fault d](../../../docs/compatibility/window-state-machine.md#what-isnt-right-and-why). No compositor that we know answers so: KWin, Weston and labwc send the state of now.
- The rest as with version 1. **Hyprland isn't tested.**

<!-- winum-test: l3-only: the answer of a compositor has no counterpart on Windows; window-states.exe was run there for the values -->
