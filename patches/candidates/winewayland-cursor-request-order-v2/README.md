# The newest cursor stays, version 2

Status: **trial**, waits for review and for L4. Not in patches/series. In step16. Replaces [winewayland-cursor-request-order](../winewayland-cursor-request-order/README.md), a remark of the review. See the [review of step15](../../../docs/compatibility/review-step15.md).

In plain words: as version 1. The comparison of two numbers is written so that it is also right by the rules of C after 2 billion cursors.

## The problem

**Source.** The difference of two signed numbers may overflow, and C doesn't say what happens then.

## The fix

The difference is made with unsigned numbers.

## Validation

| Level | |
| --- | --- |
| L0 | the whole series of step16 applies to Wine 11.23 with --fuzz=0, the changed DLLs build here. The build is step16 |
| L2 | the tests of Wine weren't run. Our own tests for windows, mouse, dialogs and locks: see the review |
| L4 | not run |

<!-- winum-test: l3-only: the Wayland driver has no counterpart on Windows -->

## Open

- Nothing new.
