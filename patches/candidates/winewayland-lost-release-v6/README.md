# A button whose window was closed by the press, version 6

Status: **candidate**, waits for review. In the [consolidated series](../consolidated/README.md) in place of [version 5](../winewayland-lost-release-v5/README.md), which stays as it is in step25 and step26. Not in patches/series. The problem is described with [version 1](../winewayland-lost-release/README.md), how it works with version 5.

**Since step31 [winewayland-lost-release-v7](../winewayland-lost-release-v7/README.md) takes its place.** This version stays as it is.

In plain words: several programs, or parts of one, may see the same click. They write down together whether a button is held. In version 5 one of them could be stopped for a moment between two lines, and go on writing when the others were further already. Now only one writes at a time.

## What was wrong with version 5

Found by the [review of step26](../../../docs/compatibility/review-step26.md) in the source, then reproduced in [sequences](../../../docs/wine-repro/winewayland-release-lost/README.md#a-process-that-stands-still-2027-01-01), where a process may now stand still at each request to the server. Never seen with real windows, and nobody has reported it.

| | What happened | Of 20 000 orders, KWin |
| --- | --- | --- |
| R150 | an older serial took the place of a newer one, since reading, comparing and writing are three requests | 2 237 times |
| R151 | the release of a press was sent after the next press, so that one was over at once | 7 times |
| R152 | a release that the server refused was made up for by the next click only, not when the mouse came into the next window | 1 406 times |
| R153 | the release of a press that the server had refused was sent | in most runs with refusals |

## The fix

- **A mutex that the processes share,** `__wine_wayland_pointer` in the session's directory. It is held while an enter, a leave or a button is handled, including the sending of the event. It is taken before the locks of the driver and with none of them or of win32u held.
- **The mouse must go on if a process is stopped with the mutex.** So nobody waits longer than 500 ms. Then it goes on without the mutex, as version 5 did, and doesn't wait again until it gets it. If its owner has ended, the next one gets it at once.
- **A release that is refused** keeps its press, and the next enter sends it.
- **A press that is refused** leaves nothing to release.
- Sending an event doesn't wait for a hook of a program: the driver sends it without a sender, and the server then doesn't wait. Read in the source of Wine.

What it costs: two more requests to the server for an enter, a leave and a press or release of a button. None for a motion.

## What is still not right

- **If the server has no memory for the property of a press, and a process stands still for a whole click,** the release can be sent twice. 176 of 20 000 orders with both in the KWin model. Without the property the driver does what vanilla Wine does.
- **If a process is stopped with the mutex,** one of 4 clicks was released twice, in three runs of [hold-pointer](../../../docs/wine-repro/winewayland-release-lost/README.md#a-process-that-stands-still-2027-01-01), in the click where the mutex came back. None stayed down.
- "The same serial or the next one, so it is still held" is a heuristic (R146), see version 5.
- sway and labwc: the button is let go too early if the enter comes while the finger is down. **Accepted by the maintainer on 2026-12-31.**
- If there is no window of Wine below, the button stays down until the pointer comes into one.
- The L3 reproducers weren't run in KWin 6 and Hyprland. Two mice on two seats aren't told apart.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, the driver builds here without a warning. The full build is step27 |
| L1 | nothing to measure: on Windows the release always comes |
| L2 | the driver has no tests. user32 input in Weston, x86_64: one failure of line 3221 |
| L3 | **sequences:** 55 kinds of 20 000 orders, 0 wrong; the 5 with `stall,props` as above. Before the last change, that is the wait only once, the same with 100 000 each. **Real windows,** 2027-01-01: release-lost 12 of 13 in KWin 5.27.11 (x86_64) and Weston 13 (x86_64), the one is "nothing below" as in version 5; drag-release over another process 4 of 4 (KWin, labwc 0.7.1), with the late end 3 of 3 (KWin x86_64, Weston i686); splitter 8 of 8 (KWin x86_64, Weston i686); edge-drag 8 of 8, on-screen 9 of 9 (KWin); all-stress (KWin) without a hang |
| L4 | **right in Inventor (DirectX 12, then 11) and AutoCAD with step28,** KDE, kwin 6.8.4, radv, 2027-01-01 |

<!-- winum-test: l3-only: Windows always tells the release; the compositor that doesn't has no counterpart there -->
