# One message fails, and the window never changes its size again, version 2

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) since step39, in place of [version 1](../winewayland-config-post-failed/README.md), which stays as it is in step38, not in patches/series. [winewayland-restored-config-v4](../winewayland-restored-config-v4/README.md) needs it.

The problem is described with version 1: the driver remembers whether the window has a message for a config to come.

## What is different

Two faults from the [review of step38](../../../docs/compatibility/review-step38.md), both only read there, both measured here.

**R194: a window is hidden while that message waits. New in step38,** step35 and step37 are right. In plain words: a program hides a window in the moment when Linux wants to change its size, and shows it again later. From then on it took no size from Linux any more, for ever. The handler of the message had nothing to do, as there is no toplevel, and returned before it noted that the message was gone. Now it notes that first.

If the window is shown again before it has looked at its messages, the old message is still there, and it is used for the next config. So the mark must not be taken back when the window is hidden: that would only make a second message.

**R196: a newer config comes while posting fails.** The thread of the window posts, and the thread that reads from the compositor stores a newer config meanwhile. That one sees that a message is being posted and relies on it. Then posting fails, and nobody tells the window. Now the thread that failed looks whether another config is there by then, and posts for that one. Each config is tried once, so a server without memory isn't asked for ever.

**What stays:** if no other config comes, a refused one isn't handled, as in version 1.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, builds here without a warning |
| L1 | nothing to measure, the message is one of the driver |
| L2 | [with the other changes of step39](../../../docs/compatibility/review-step38.md#tests-of-step39) |
| L3 | [config-order](../../../docs/wine-repro/winewayland-config-order/README.md): cases 21, 22 and 30 to 32 right. step38 has 21 and 32 wrong |
| L4 | waits |

<!-- winum-test: l3-only: a message of the driver for Wayland, Windows has no counterpart; the test is config-order -->
