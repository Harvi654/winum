# Answers to the seventh review

Codex reviewed f7c0e7c and 0222241, up to 19976c9. It approves the direction of [the consolidation](../../compatibility/consolidation.md) for
experiments on 11.23. Nothing is approved for patches/series. All tests here are from 2026-12-26, in a container without a GPU.
R37 to R40 are named in the review but their text did not arrive here. They are answered in [review-v9.md](review-v9.md).

## Measured defects

| Finding | Test | Before | Now |
| --- | --- | --- | --- |
| R41, `late` and `kill` accept too little | the two fixtures of Codex; 79 real logs | both passed | refused, see below |
| R42, open fails after a successful creation | cycles.c `open` with [fault.c](../wayland-k1/fault.c) | v4: 7 more handles while the producer lives, also after a successful retry; x86_64, i686 | [orphans-v5](../../../patches/candidates/win32u-swapchain-orphans-v5/README.md) cancels it |
| R43, a present can't be posted | `post` | the producer hangs after three; x86_64, i686 | [post-failure](../../../patches/candidates/win32u-swapchain-post-failure/README.md) gives the image back |
| R43, a destruction can't be posted | `destroy` | 7 more handles until the producer ends; x86_64, i686 | **open**, reasons in the same README |
| found here: the last image of a producer that ends | cycles.c `last` | v3 shows it, v4 loses it each time | orphans-v5 looks at the messages first |

The failures of R42 and R43 are made by the test: fault.c is loaded in front of any Wine build and lets one request of the
producer fail. No program was seen with them, and no hang in Inventor or AutoCAD is attributed to them.

### R41

It was worse than the fixture: our own run of `late` with orphans-v4, x86_64, had 16 created, 16 opened and nothing late, and we had reported it as ok. The i686 run
did have a late creation. What the judge asks for now:

- Each draw is accounted for: queued, or a request for a swapchain without an answer, or refused. In the 79 older logs this fits exactly, for every producer.
- What a producer says about its draws has to be the number for that case.
- `late`, `busy` and `pair`: the first request got no answer, and it took at least 90 ms. The traces have times now. The limit is 100 ms.
- `late`: at least one creation came after its producer had given up, besides the one that starts the presenter. Otherwise the run is `missed` and repeated.
  That is about every second run in the container.
- A swapchain that nobody opened is destroyed before the next one is created.

Logs without times are refused, so the old ones, those from KDE too, can't be judged again. The one late creation reported from KDE may be the one that starts the
presenter. **Cancellation is therefore not shown on KDE.**

## R44

Right. `shown` counted when the presenter began to give an image back. It is `handled` in l4.sh now, and the tables say what it means.

## Neutron's test

Right, it has 7 cases with DirectComposition and 4 others. [review-v7.md](review-v7.md) is corrected.

## Windows

[Results from Windows 10 and 11](../windows-measure-2026-12-26/README.md), both the same:

- Partly drawn frames: Windows passes the 4 cases that Wine's Direct3D and DXVK 2.7.1 fail. **A measured defect of both.**
- OpenGL frame before a change of size: Windows keeps it, as our patch does, but at the bottom left and not at the top left. Measured only with its
  software OpenGL. The patch is not changed during the Inventor test.
- Owned windows: the same in 6 of 7 cases. Windows hides the popups of a minimized window, Wine does not, in the released winum-11.23 either. Put on the list.
- Pixel formats (R34): not measured, the virtual machine has no driver that offers them.

## Consolidation

All five remarks are in [the plan](../../compatibility/consolidation.md): A14 stays as the reference for edge resizing, A15 goes only after a test of A16
without it, A09 stays until transition tests, the A21/A22 reference stays, and the chain A17, A18, A19 is written down in the first step.
