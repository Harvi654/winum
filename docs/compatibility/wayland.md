# Wayland integration coverage

[Guide](README.md) · [Review brief](review.md) · [Experiment record](evidence.md) · [Vanilla source map](wine-11.23.md) · [Candidate inventory](inventory.md)

## Freeze the comparison

| Reference | Role |
| --- | --- |
| [Wine 11.23](https://github.com/wine-mirror/wine/tree/wine-11.23) | Unmodified source for the initial comparison |
| [winum-11.23-2](https://github.com/Harvi654/winum/tree/b70da6799a6f115b0f900c2ad6c8a446880e4e9a) | Released baseline, including client z-order v3 and foreign cursor v4 |
| [PR 14](https://github.com/Harvi654/winum/pull/14) at [eac7111](https://github.com/Harvi654/winum/tree/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/tools/wayland-harness) | Inventor reference and harness from @krokosik |
| [AutoCAD at 9b6b87c](https://github.com/Harvi654/winum/tree/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates) | Historical fallback trial, run 51082554554 |
| [Earlier comparison notes](https://github.com/Harvi654/winum/blob/f86074c9aa4645b622d63f5fd9e6e9b06f1f348d/docs/wayland-integration-14.md) | Historical plan. Its parallel release section predates publication. |

PR 14 at eac7111 retains the winum-11.23-1 normal series and build number.
The four additions in winum-11.23-2 are already in the integration baseline. Identify the actual applied
series in each trial before comparing results. A directory can contain
unused alternatives. Recheck a changed PR head before importing anything.

## Proposed cases for the combined build

All rows below are **pending** for the combined build.
See the [harness assessment](harness.md) before using any automated result.

| Native session | 100% | 125% | Method |
| --- | --- | --- | --- |
| KDE / AMD | pending | pending | Manual or separate KWin probe |
| Hyprland / NVIDIA | pending | pending | Nested Hyprland harness after validation |

Compare scales within each row on the same host. Between rows both GPU
and compositor vary. To isolate compositor effects run both compositors
on the same GPU at fixed scale. To isolate GPU effects hold compositor
and scale fixed and document driver differences. Mark missing cells
unavailable. The PR harness uses Hyprland-specific controls. A shared Wine test under Xvfb leaves native Wayland
untested. Preserve explicit driver selection in shared code.

| Mechanism | Reproducer or transition | Check and control |
| --- | --- | --- |
| Child stacking | A → raise B → nested B → remove B, present A throughout | Compare [stack and churn](../wine-repro/winewayland-cad/README.md), repeat after recreating parent |
| Child clipping | Shrink parent without a new frame, then draw, switch drawings twice | Check crop origin and visible panel, keep owned menus free to extend outside |
| Remote presentation | Inventor GPU Home → part → Home, AutoCAD Start → drawing | Check first frame, stale frames and exit latency against local presentation |
| Owned windows | Open, move owner, cancel, reopen, disable owner with modal dialog | Check placement, focus return and clicks on background |
| Frame and scale | Floating → tile → drag maximize → restore → button maximize | Compare client, work area, edges and pointer on both monitors, repeat without trial registry overrides |
| Layering and fullscreen | Show shadow, hide, restore, toggle fullscreen | Check alpha, stale pixels and pointer confinement, include ordinary captioned windows |
| Hidden or synchronized child | Cover → resize → reveal a nested child | Track ancestor commits, suppressed callbacks and first fresh frame |
| Buffer lifetime | Resize an odd width at fractional scale during presentation | Check viewport and acquire/release evidence where supported |
| Cursor and keyboard | Move over embedded content, select line and Delete | Check local and [foreign cursor](../patches/win32u-cursor-foreign-process.md), focus and actual erase |
| Shutdown | Close after Home and after editing, repeat | Count complete exits, measure pickup to reply and timeouts, retain slow outliers |

First check [remote GL with released v3](integration-risks.md), especially
foreign children missing from the host driver lookup. Follow with mixed
GDI/GPU overlap and the independent IME lock-order experiment.

Start with the overlapping surfaces. Check for duplicate presenters,
foreign cursor handling and scale-event locking. Compare hide-obscured-client
and current-client-surface together with clipping and z-order. Then tackle
popup ownership and work area. Keep GDI fallback performance and the
[EDIT layout experiments](https://github.com/Harvi654/winum/tree/f86074c9aa4645b622d63f5fd9e6e9b06f1f348d/docs/wine-repro/user32-edit-wrap)
in their own review. The intermittent DIM hang remains unattributed.

For each conflict record who owns the decision, which lock protects it,
what invalidates cached state and what happens when the window disappears
between lookup and commit. Choose a single implementation only after
comparing the competing explanations with the same probe.
