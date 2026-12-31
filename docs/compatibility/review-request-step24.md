# Review request: step24, before the consolidation

[Guide](README.md) · [R132 to R140, answers](review-step21.md) · [One build from both sides](consolidation.md) · [Results in both programs](baseline.md)

For an independent reviewer who did not write the patches. Read only. Nothing is approved for patches/series, and this doesn't ask for it. Findings continue at R141. **Answered on 2026-12-31:** [the findings](review-step24.md).

**step24** is run 53026631160, commit f796d78b, 160 patches. The state to read is the commit of this file on `topic/compatibility-guide`. step16 is unchanged. krokosik was asked in pull request 14 on 2026-12-31 to test step24 on NVIDIA, Hyprland and at 1.25, so it stays as it is.

**The question:** can the consolidation on 11.23 begin with step24 and the third patch below?

## To read

| Patch | In step24 | Why |
| --- | --- | --- |
| [winewayland-lost-release-v4](../../patches/candidates/winewayland-lost-release-v4/README.md) | yes | **the most important one,** your R132 to R136. It is not the version you read: versions 2 and 3 were made and dropped on the same day, because runs in the current sway and labwc showed a button that stays down |
| [win32u-foreign-cursor-names-v3](../../patches/candidates/win32u-foreign-cursor-names-v3/README.md) | yes | your R137 to R139. The test passed on Windows 10 and 11, both architectures, 81 tests, 0 failures |
| [winewayland-initial-state](../../patches/candidates/winewayland-initial-state/README.md) | **no** | new, small. The fullscreen state was requested after the first commit, as in Wine 11.23 |

## What the maintainer saw

KDE Plasma 6.8.4, Wayland, AMD RX 9060 XT, radv Mesa 26.3.2, one monitor at 100 %, 2026-12-31:

| Program | Result |
| --- | --- |
| Inventor 2027, DirectX 12, 399 and 120 s | right. Exit code 0, 1148 of 1148 and 187 of 187 images back. One small thing: the menu of the right mouse button flies in from the lower right |
| AutoCAD 2027, 176 s | right. 617 of 617 images back. Exit code **96** again, not explained. The graphics driver wasn't written down |

## Measured, concluded, accepted

- **Measured** for lost-release-v4: one press, one release in 4 of 4 drags over a window of another process in KWin 5.27, Weston 13, sway 1.12, labwc 0.7.1 and 0.20.3. sway and labwc 0.20.3 with the build itself, the others with the same driver built here.
- **Accepted deviation,** by the maintainer, 2026-12-31: in labwc, and in two cases in sway, the button is released too early if its window is gone while it is held.
- **Measured** for initial-state: 47 of 150 windows were first shown as normal ones in KWin 5.27, 0 of 150 with the patch. Weston 11 of 25, then 0. labwc 0.7.1 4 of 25 before and after.
- **Concluded [?]:** that this is what the maintainer sees. The way of the menu in his video fits the script of KWin 5.27 for a window that becomes fullscreen, in length, curve and start. KWin 6.8.4 and Inventor's own protocol were not recorded.
- **Not measured:** the lost release in KWin 6 and Hyprland. Three attempts to run KWin 6 in the container gave no result.

## Where a second opinion helps most

1. **The tickets of lost-release-v4.** A press sets a property of the desktop window, and only who removes it sends the release. Is there an order of press, leave, enter and release, in one or two processes, that loses the release, sends it twice, or swallows a real one because the ticket is gone?
2. **Its two serials.** The leave keeps 23 bits of its serial, the enter 31, and both are compared with wrapping. The rule "the same serial or the next one means still held" is from measurements of five compositors, not from the protocol. Is there a case where it is wrong that we didn't name?
3. **The leave asks for the lock of the window data** to see whether the surface still has a role. Does that fit the order of the locks everywhere?
4. **initial-state** reads the state before the role is given, and leaves the later request in, so the compositor is asked twice. Is there a window, minimized, hidden and shown again, or with an owner, for which the earlier moment has an old state?
5. **The cursor data:** the names come behind the image and are left out if there is no room. Are all the sizes that come from another process checked now?

## Proposed

1. One consolidated build on 11.23 from step24:
   - winewayland-initial-state comes in;
   - win32u-layered-empty-part goes into win32u-layered-source-dc, and winewayland-undrawn-below into winewayland-hidden-owner;
   - R127 and R129;
   - the presenter patch credits krokosik by his handle;
   - old pages that still say "L4 not run" are corrected.
2. All tests again, both programs, and what comes back from NVIDIA and Hyprland. Then a review of the whole series.
3. Patches of their own afterwards: the flood of WM_WINE_UPDATEWINDOWSTATE, capture-lost.
4. Wine 12.0, all tests again. Then SOLIDWORKS.
