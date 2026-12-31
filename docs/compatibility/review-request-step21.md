# Review request: step17 to step21

[Guide](README.md) · [R124 to R131, answers](review-step16.md) · [One build from both sides](consolidation.md)

**Answered on 2026-12-31, see [the answers](review-step21.md).**

For an independent reviewer who did not write the patches. Read only. Nothing is approved for patches/series, and this doesn't ask for it. Findings continue at R132.

Commits: `82cd3525..` up to the commit of this file, on `topic/compatibility-guide`. step16 is unchanged, it is still the reference of 11.23 and what is tested on NVIDIA and Hyprland. **step20** is run 52987111531, commit 2bb58bb0. **step21** is run 53003404831, commit 1d9932bc.

**The question:** can these five patches go on to the consolidation, together with step16?

## To read

| Patch | Since | Why |
| --- | --- | --- |
| [win32u-layered-empty-part](../../patches/candidates/win32u-layered-empty-part/README.md) | step17 | your R124. Measured: step16 hangs after 5 to 29 rounds, with the patch 55102 and 40056 rounds without a hang |
| [winewayland-destroyed-cursor](../../patches/candidates/winewayland-destroyed-cursor/README.md) | step18 | the pointer keeps its image when a cursor in use is destroyed, as on Windows. It was **not** the cause of the lost pointer in Inventor. Should it stay all the same? |
| [win32u-foreign-cursor-names-v2](../../patches/candidates/win32u-foreign-cursor-names-v2/README.md) | step19, the test step21 | the data that the server keeps for a cursor get two names of variable length. Are all the sizes checked? |
| [winewayland-lost-release](../../patches/candidates/winewayland-lost-release/README.md) | step20 | **the most important one.** A button is released when the pointer enters a surface and Windows still believes it held. A property of the desktop window tells it to the other processes. In labwc the release comes too early now |
| [winewayland-undrawn-below](../../patches/candidates/winewayland-undrawn-below/README.md) | step21 | your R125, two conditions |

## What the maintainer saw

KDE Plasma 6.8.4, Wayland, AMD RX 9060 XT, radv Mesa 26.3.2, 2026-12-31:

| Build | Program | Result |
| --- | --- | --- |
| step18 | Inventor 2027 | the pointer was lost once more, and the arrow over the Home page was another one than elsewhere |
| step19 | Inventor 2027 | the arrow is the same everywhere. The pointer was lost again, and the record showed why |
| step20 | Inventor 2027, DirectX 12, 388 and 109 s | **everything right, the pointer is always seen.** Exit code 0 |
| step20 | AutoCAD 2027, 322 s | nothing changed, nothing got worse. 797 of 797 images back. Exit code **96** again, not explained |
| step21 | - | not run |

## Your findings, what became of them

- **R125:** measured for one kind of window, corrected.
- **R126:** a test with a wait built in didn't find a fault. No patch.
- **R128:** the walk ends while other threads change the owners. The test found something else: PeekMessage() doesn't return while about 20000 changes a second come in, because of our message WM_WINE_UPDATEWINDOWSTATE. Vanilla Wine sends none there. No program is known that does it. Is that worth a patch now?
- **R127, R129:** at the consolidation. **R130:** open, KWin 6 and Hyprland. **R131:** l4.sh is done, the old pages at the consolidation.

## Where a second opinion helps most

1. **winewayland-lost-release.** Is the enter the right moment? Can a drag and drop, a resize by the compositor, or a second seat enter a surface while a button is really held? Two processes read and remove the same property: can a release be lost or sent twice?
2. **The test on Windows** of the cursor names compares the two processes with each other and not with fixed values. Is that enough?
3. **Differences found on Windows and not corrected,** [capture-lost](../wine-repro/windows-measure-capture-2026-12-31/README.md): Windows sends a move and WM_SETCURSOR by itself when the window that holds the mouse is disabled or its process ends, and it frees the mouse when the top-level parent is hidden and shown again. Is one of them a reason to act before the consolidation?

## Proposed

1. NVIDIA and Hyprland with step16, as before.
2. The consolidation on 11.23, with step16 and those of these patches that you agree with.
3. Wine 12.0, all tests again. Then SOLIDWORKS.
