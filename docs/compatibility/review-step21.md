# Review of step17 to step21, and step24

[Guide](README.md) · [What was asked](review-request-step21.md) · [Review of step16](review-step16.md) · [One build from both sides](consolidation.md)

Answers to the independent review (Codex) of commit 1d9932bc, 2026-12-31. Its decision: go on with the consolidation on 11.23, step16 stays the reference. win32u-layered-empty-part, winewayland-destroyed-cursor and winewayland-undrawn-below go in. The other two needed work. Nothing is approved for patches/series.

| | Finding | Answer | State |
| --- | --- | --- | --- |
| **R132** | the enter alone is no proof that a button was released, labwc | **Agreed, and it was worse than that:** in KWin 5.27 step20 and step21 end a drag that goes from a layered window to the one below. Corrected: only if the window is gone, or if something happened in between. **No general solution for sway and labwc:** they send the same whether the release will be told or not | [winewayland-lost-release-v4](../../patches/candidates/winewayland-lost-release-v4/README.md). The early release there is a deviation that **the maintainer has accepted**, 2026-12-31 |
| **R133** | a process may overwrite the shared buttons with an old state | Agreed, **corrected.** They are written once, at the leave, by the process that has the button. With a wait of 0.3 s built in the results were the same (version 2) | the same patch |
| **R134** | a resize that ends over another process gives two releases | **Measured, it was so:** two in KWin and Weston, up to three in labwc. One now | the same patch, [drag-release other](../wine-repro/winewayland-drag-release/README.md#a-window-of-another-process-below-2026-12-31) |
| **R135** | "released already" was kept in one process and set before it was sent | The field is gone. Each press leaves a property, and who removes it sends the release | the same patch |
| **R136** | the test counted in one process only | Agreed, "never two" was more than it showed. All processes count now, with too early, held afterwards, and whether the measurement is complete | [release-lost](../wine-repro/winewayland-release-lost/README.md) |
| **R137** | the names can push a large cursor over the limit | **Measured, it was so** for a color cursor of 252x252. The image comes first now | [win32u-foreign-cursor-names-v3](../../patches/candidates/win32u-foreign-cursor-names-v3/README.md) |
| **R138** | more checks of what is read | done | the same patch |
| **R139** | equal answers may both be empty | The first process has to have a module, the right number and the right name. No fixed path. The first test **passed on Windows 10 and 11**, the longer one, 81 tests, [too](../wine-repro/windows-l1-cursor-names2-2026-12-31/README.md) | the same patch |
| **R140** | the kept picture may be a wrong one | **Measured:** it is the one that GetCursorInfo() names, also between two windows. If a picture can't be read for another reason it may be wrong. The page keeps measured and not measured apart now | [winewayland-destroyed-cursor](../../patches/candidates/winewayland-destroyed-cursor/README.md) |

R124: the wording was wrong and is corrected. The DC of the source is still used, before the lock.

## A regression of ours: PeekMessage() that doesn't return

**Confirmed,** from [owner-storm](../wine-repro/winewayland-lock-stress/README.md). If other threads change the owner of a window without a pause, each change posts WM_WINE_UPDATEWINDOWSTATE, and PeekMessage() handles them for as long as they come. The first thread does nothing else, Wine 11.23 goes on. No program is known that does it.

It gets a patch of its own: one message at a time for a window, and a mark for a change that comes while it is handled. The test has to show that the first thread goes on, that the messages of the program arrive, that the last state is right, and that a window may be destroyed in between. A limit of time in PeekMessage() is not the way.

## What stays apart

- [capture-lost](../wine-repro/windows-measure-capture-2026-12-31/README.md): a process that ends and a disabled window get a patch after the consolidation. A disabled parent needs a test first. For a parent that is hidden and shown, what the change of the foreground does has to be taken out first. The hidden child stays as it is.
- Two mice on two seats.
- A button that goes up where no window of Wine is.

## step24

**step24** is step21 with winewayland-lost-release-v4 and win32u-foreign-cursor-names-v3 for the versions before. 160 patches. For whoever builds it: [trial-tree.sh](trial-tree.sh).

step22 and step23 had versions 2 and 3 of the first one. Runs in the current sway and labwc showed on the same day that they weren't enough: a button could stay down. Neither is for anybody.

## Order

1. Done, 2026-12-31: Inventor and AutoCAD are right with step24, and the longer cursor test on Windows passed. New and small: [the menu that flies in](../../patches/candidates/winewayland-initial-state/README.md), corrected here, for the next build.
2. NVIDIA and Hyprland with step24, [the guide](testing-nvidia-hyprland.md). step16 only to compare, if something is wrong. What of pull request 14 is in it is [counted here](pr14-used.md).
3. Consolidation on 11.23: win32u-layered-empty-part goes into win32u-layered-source-dc, winewayland-undrawn-below into winewayland-hidden-owner. R127 and R129.
4. The regression above, capture-lost, Wine 12.0, SOLIDWORKS.
