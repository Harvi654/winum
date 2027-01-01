# A button whose window was closed by the press, version 5

Status: **candidate**, waits for review. It took the place of [version 4](../winewayland-lost-release-v4/README.md), which stays as it is in step24. In step25 and step26, then replaced by [version 6](../winewayland-lost-release-v6/README.md). Not in patches/series. Applies after [winewayland-held-buttons-v2](../winewayland-held-buttons-v2/README.md). The problem is described with [version 1](../winewayland-lost-release/README.md), what the compositors do with version 4.

In plain words: a button is let go for the programs when the mouse comes into the next window, but only if nobody else would tell of it. New in this version: **the programs keep apart one press of a button from the next one**, and all of them agree on whether it is held.

## What was wrong with version 4

Found by the review of step24 in the source (R141 to R144), then reproduced:

| | What happened | Shown by |
| --- | --- | --- |
| R141 | Every press of a button left the same mark. A program that was told late about the end of a resize took away the mark of the **next** press, in another window. A press of 1.5 s was over after 0.8 s | [drag-release again](../../../docs/wine-repro/winewayland-drag-release/README.md), KWin and Weston, 3 of 3; sequences |
| R142 | If the enter was handled before the leave, the new window didn't know that the button was held. The next leave didn't count then | [sequences](../../../docs/wine-repro/winewayland-release-lost/README.md#every-order-of-the-events) |
| R143 | If the server refused the mark, the press was sent and its release never | sequences |
| R144 | If the server refused the release, the mark was gone, and nobody could release it later | sequences |

Nobody has reported one of them from a program.

## The fix

- **Each press has a property of its own** on the desktop window, with the serial of the press in its name. Removing it is one request to the server, so exactly one process can do it, and it can't remove the one of another press. Only who removes it sends the release.
- **`button`** says which press of a button is the last one. An enter finds the presses there that are still held, whoever got them.
- **`left` and `entered`** are the serials of the last leave with a button held and of the last enter. They only go forward. **`lost`** says which press nobody will tell the end of: its surface is gone, or the compositor moves or resizes the window with that button. It is kept for each button.
- **The enter and the leave write first and look afterwards,** both with the same function, so the order doesn't matter.
- **Whether a button is held** is asked each time, instead of being remembered. Another process may have ended it. This is one request to the server for each motion while a button is held, and none otherwise.
- **A refusal of the server:** without the property of a press, the release of the compositor is passed on as vanilla Wine does. A release that is refused keeps its press, and the next one who can sends it. NtUserSendHardwareInput() returns an NTSTATUS here, 0 is success.

## What is still not right

- **"The same serial or the next one, so it is still held" is a heuristic** (R146). It is what KWin was seen to do, the protocol doesn't promise it. If another event gets a serial between the leave and the enter, a key for example, a drag that goes from one surface to another ends too early. The arithmetic itself is right over both borders of the serials, sequences goes there.
- sway and labwc: the button is let go too early if the enter comes while the finger is down. **Accepted by the maintainer on 2026-12-31.**
- If there is no window of Wine below, the button stays down until the pointer comes into one. If the property can't be kept and the window closes, until the next click.
- If a process handles a whole click later than another process handles the next press, the two are mixed up. The events are read by a thread that does nothing else, so this was neither seen nor tried.
- The L3 reproducers weren't run in KWin 6 and Hyprland. L4 was in KWin 6.8.4. Two mice on two seats aren't told apart. A window that is destroyed while the compositor moves it wasn't tried.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0, the driver builds here without a warning (x86_64 unix side, there is no other). The full build is step25, run 53054784266, both architectures |
| L1 | nothing to measure: on Windows the release always comes |
| L2 | the driver has no tests. user32 input in Weston, x86_64: the same failures as step24, line by line |
| L3 | sequences: 2 500 000 random orders in five compositors, with a key in between, over the borders of the serials, and with refusals of the server: 0 wrong. **The same test finds faults of version 4 in all 25 modes.** It also found one in the first draft of this version, the serial 0 wasn't kept. drag-release over a window of another process: 4 of 4 in KWin, Weston and labwc 0.7.1, x86_64 and i686; with the late end of the resize 3 of 3 in KWin and Weston, both; with two buttons the right one is held as long as it was in all three. release-lost: as version 4, 12 of 13 in KWin and Weston, labwc 0.7.1 too early in 10. splitter 8 of 8 (KWin x86_64 and i686, Weston), edge-drag 8 of 8, on-screen 9 of 9 |
| L4 | **right in Inventor and AutoCAD with step26,** KDE, kwin 6.8.4, radv, 2027-01-01 |

<!-- winum-test: l3-only: Windows always tells the release; the compositor that doesn't has no counterpart there -->
