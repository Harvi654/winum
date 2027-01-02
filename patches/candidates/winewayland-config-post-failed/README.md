# One message fails, and the window never changes its size again

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step38, not in patches/series. For R190 of the [review of step37](../../../docs/compatibility/review-step37.md). [winewayland-restored-config-v3](../winewayland-restored-config-v3/README.md) needs it.

In plain words: the computer has no memory left for a moment. After that, a window doesn't become large or small any more when Linux asks for it, until the program is started again.

## The problem

The driver stores what the compositor asks for, and posts a message to the window. If something is stored already it posts none, because one is on its way. When NtUserPostMessage() fails that isn't true, and nothing is ever posted again.

**Measured,** cases 30 and 31 of [config-order](../../../docs/wine-repro/winewayland-config-order/README.md#a-message-cant-be-posted-r190), with one message refused on purpose: Wine 11.23, step35 and step37 take none of the later configs.

## The fix

The driver remembers whether the message is posted, in place of whether a config is there. All places use one function for it. If it fails, the config stays and can be replaced by a newer one. The next config posts again.

**What stays:** if no other config comes, the refused one isn't handled. Nothing tells when the server has memory again.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, the message is one of the driver |
| L2 | [with the other changes of step38](../../../docs/compatibility/review-step37.md#tests-of-step38) |
| L3 | cases 30 and 31 right, the next config counts |
| L4 | waits |

<!-- winum-test: l3-only: a message of the driver for Wayland, Windows has no counterpart; the test is config-order -->
