# Wayland candidate inventory for Wine 11.23

[Guide](README.md) · [Source map](wine-11.23.md) · [Risks](integration-risks.md) · [Replay](../wine-repro/wayland-inventory/README.md) · [External comparison](external-comparison.md)

**Decision.** Preserve the released baseline. Test the foreign child case
before porting visibility or changing the presenter. No row below approves
a patch for the series. This is a source inventory and a set of test
questions. The review of complete implementations and CI remains open.

## What was actually selected

| Reference | Normal series | Additional patches |
| --- | --- | --- |
| [11.23-2](https://github.com/Harvi654/winum/tree/b70da6799a6f115b0f900c2ad6c8a446880e4e9a) | 90 | None |
| [AutoCAD fallback](https://github.com/Harvi654/winum/actions/runs/51082554554) | Same 90 files | A01–A20 |
| [AutoCAD wrap](https://github.com/Harvi654/winum/actions/runs/51103800309) | Same 90 files | A01–A21 |
| [AutoCAD rect](https://github.com/Harvi654/winum/actions/runs/51106205670) | Same 90 files | A01–A22 |
| [PR 14](https://github.com/Harvi654/winum/pull/14) at eac7111 | 86 from 11.23-1 | Contributor's stated order B01–B13. B14 retained for history. |

The two active sets contain 33 distinct patch payloads across 35 entries
when using rect. Two pairs match byte for byte. Similar goals do not
establish identical implementations. The PR series alone does not select
the candidates. Preserve @krokosik's attribution for imports and adaptations.

The AutoCAD recipe inserts A01–A03 between released client stacking v3
and foreign cursor v4. A04 follows the cursor. The remaining additions
follow in numerical order. Two inputs come from a debug directory even
in the clean trial. Do not copy a directory or concatenate series blindly.

## A — AutoCAD trial order

The source link on each ID identifies the exact patch. The last column
gives the interaction to verify. Adjacent rows show assembly order, which
by itself does not prove a hard dependency.

| ID | Patch | Main code or decision | Interaction and required control |
| --- | --- | --- | --- |
| [A01](https://github.com/Harvi654/winum/blob/e01445dba19beef300b97699b41e6d1d093ef2c9/patches/candidates/winewayland-remote-child-zorder/winewayland-remote-child-zorder.patch) | winewayland-remote-child-zorder | wayland_update_remote_client and order-only invalidation | Orders and detaches foreign clients. Isolate [single-surface K1](remote-order.md) before testing replacement. |
| [A02](https://github.com/Harvi654/winum/blob/ac9f5f3298cd68f5f8e56b655ba0af50d40c4458/patches/candidates/winewayland-client-subsurface-clipping/winewayland-client-subsurface-clipping.patch) | winewayland-client-subsurface-clipping | get_gl_clip and EGL size | Local GL. Compare partially clipped and fully visible children, including source origin after resize. |
| [A03](https://github.com/Harvi654/winum/blob/ac9f5f3298cd68f5f8e56b655ba0af50d40c4458/patches/candidates/winewayland-client-subsurface-clipping/remote/winewayland-remote-gl-clip.patch) | winewayland-remote-gl-clip | Remote parent viewport and crop | Builds on A01/A02. Check held-frame crop after quiet shrink with and without A19. |
| [A04](https://github.com/Harvi654/winum/blob/264edcae8b1dc658c918a710104faaa57b9fa38e/patches/candidates/win32u-palette-broadcast/win32u-palette-broadcast.patch) | win32u-palette-broadcast | display_uses_palette, focus and activation | Shared input path. Isolate latency from popup placement. Keep real palette messages on palette displays. |
| [A05](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/winewayland-owned-popup-placement/winewayland-owned-popup-placement.patch) | winewayland-owned-popup-placement | is_window_managed | Reconcile with B04. Check active borderless menus and ordinary managed dialogs. |
| [A06](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/winewayland-owned-subsurface-move/winewayland-owned-subsurface-move.patch) | winewayland-owned-subsurface-move | wayland_surface_reconfigure_subsurface | Follows A05. Move an existing popup without resizing or repainting. |
| [A07](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/winewayland-disabled-owned-popup/winewayland-disabled-owned-popup.patch) | winewayland-disabled-owned-popup | is_disabled_owned_popup | Keep placement through modal disable. Verify disabled controls cannot activate. |
| [A08](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/winewayland-popup-dialog-hide/winewayland-popup-dialog-hide.patch) | winewayland-popup-dialog-hide | keep_owned_popup | Extends A07 through hide before destruction. Repeat cancel with another dialog still visible. |
| [A09](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/win32u-remote-frame-handoff/win32u-remote-frame-handoff.patch) | win32u-remote-frame-handoff | begin_handoff and check_remote_handoffs | Follows remote ordering. Check quiet moves with and without A19 and delayed root timer delivery. |
| [A10](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/winewayland-vulkan-child-clipping/win32u-vulkan-swapchain-extent.patch) | win32u-vulkan-swapchain-extent | Vulkan creation and client callback interface | Build the shared header and affected DLLs with A11. Include a driver without the callback. |
| [A11](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/winewayland-vulkan-child-clipping/winewayland-vulkan-child-clipping.patch) | winewayland-vulkan-child-clipping | wayland_client_set_swapchain_extent and client_region_empty | Uses A10 and earlier clipping changes. Verify drawing switches, a tiny reported limit and quiet parent shrink. Compare B02. |
| [A12](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/debug/frame-metrics/primary-work.patch) | primary-work | Monitor work area override in sysparams.c | Trial input from debug/frame-metrics. Requires supplied WINUM_WORK_RECT. Remove reliance on manual geometry before rollout. |
| [A13](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/wayland-presenter-clean/winewayland-configure-frame.patch) | winewayland-configure-frame | keep_maximized_frame | Opt-in 96 DPI experiment with A12. Compare drag and button maximize against B10. |
| [A14](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/debug/frame-metrics/metric-client.patch) | metric-client | trial_client_rect | Debug directory, primary display and 96 DPI assumptions. Check normal caption, owned window and secondary monitor without trial settings. |
| [A15](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/winewayland-delete-translation/winewayland-delete-translation.patch) | winewayland-delete-translation | add_xkb_layout in wayland_keyboard.c | Translation probes alone did not restore erase. Keep keypad, Ctrl+Backspace and printable key controls. |
| [A16](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/wayland-presenter-clean/imm32-direct-delete.patch) | imm32-direct-delete | ImeProcessKey | Separate from A15. Synthetic layout marker can match another driver. Check active composition and normal text editing. |
| [A17](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/winewayland-gl-other-process/winewayland-gl-other-process.patch) | winewayland-gl-other-process | is_remote_toplevel | Identical to B01. Select once. Compare local GL and a genuinely foreign root. |
| [A18](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/win32u-remote-swapchain-finish/win32u-remote-swapchain-finish.patch) | win32u-remote-swapchain-finish | glFinish before queueing | Identical to B11. Measure stale images and throughput independently of presenter timing. |
| [A19](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/wayland-presenter-clean/win32u-presenter.patch) | win32u-presenter | swapchain_presenter_thread and invalidation messages | Adapted from B12 for A01/A09, preserving order-only invalidation and a wrapping wire clock. Choose one presenter. Check busy host, WOW64, producer and host loss and presenter exit. |
| [A20](https://github.com/Harvi654/winum/blob/9b6b87c29c1a283162895fe6fc2f6cd854b1b633/patches/candidates/gdi32-empty-fallback/gdi32-empty-fallback.patch) | gdi32-empty-fallback | ScriptStringAnalyse | Per-analysis empty fallback cache. Compare DIM latency and glyph output. Keep separate from layout. |
| [A21](https://github.com/Harvi654/winum/blob/5c982e67ee3c226ac01c6ed702ad92ed823f9cc6/patches/candidates/comctl32-edit-forced-wrap/comctl32-edit-forced-wrap.patch) | comctl32-edit-forced-wrap | v6 EDIT forced break count | Added by wrap. Test exact widths, narrow controls and surrogate pairs. |
| [A22](https://github.com/Harvi654/winum/blob/8190ece9aa67a2203880033ad024c7da2cf2466b/patches/candidates/comctl32-edit-rect/comctl32-edit-rect.patch) | comctl32-edit-rect | EDIT_SetFormatWidth | Added by rect after A21. Test existing text, margins, caret and EM_SETRECTNP repaint behavior. |

**Evidence boundaries.** The [AutoCAD recipe](https://github.com/Harvi654/winum/blob/9b6b87c/.github/workflows/test-empty-fallback.yml)
and [manifest](https://github.com/Harvi654/winum/blob/9b6b87c/patches/candidates/wayland-presenter-clean/manifest)
establish composition. The [foreign child investigation](https://github.com/Harvi654/winum/blob/e01445d/patches/candidates/winewayland-remote-child-zorder/README.md)
and [handoff record](https://github.com/Harvi654/winum/blob/9b6b87c/patches/candidates/win32u-remote-frame-handoff/README.md)
describe related trials. The [Vulkan panel](https://github.com/Harvi654/winum/blob/f86074c/docs/patches/winewayland-vulkan-child-clipping.md)
and [EDIT records](https://github.com/Harvi654/winum/blob/f86074c/docs/wine-repro/user32-edit-wrap/README.md)
cover separate symptoms. A clean rerun leaves the isolated DIM hang open.

## B — Inventor proposal and intersections

R and F are **individual** dry runs on the released series and fallback
respectively. Yes allows line offsets with zero fuzz. No includes patches
already present, missing dependencies and context conflicts. The original
B01–B13 sequence applied on the older base in the scoped replay.
The linked candidate directories include the author's notes. Treat
[harness results](harness.md) as exploratory.

| ID | Patch | R | F | Main code, disposition and next check |
| --- | --- | --- | --- | --- |
| [B01](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-gl-other-process/README.md) | winewayland-gl-other-process | yes | no | A17. Keep one copy. Check foreign root selection before changing order. |
| [B02](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-hide-obscured-client/README.md) | winewayland-hide-obscured-client | no | no | wayland_client_surface_is_shown. Reconcile with v3 and A01/A11. Compare fully covered, partially covered and revealed clients with a live producer. |
| [B03](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-current-client-surface/README.md) | winewayland-current-client-surface | no | no | wayland_client_surface_is_stale depends on B02. Test two producers on one HWND and A09 handoff. Standalone rejection cannot diagnose this dependency. |
| [B04](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-unmanaged-owned-popup-v2/README.md) | winewayland-unmanaged-owned-popup-v2 | no | no | is_window_managed and WindowPosChanged overlap A05–A08. Test WPF shadows, Extrude panel, borderless menu and ordinary dialog. |
| [B05](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-foreign-cursor/README.md) | winewayland-foreign-cursor | yes | yes | Driver fallback in wayland_pointer_set_cursor_shape. Omit initially because released v4 handles foreign static cursors. Test unsupported shapes separately. |
| [B06](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-scale-event-deadlock/README.md) | winewayland-scale-event-deadlock | no | no | wp_fractional_scale_handle_scale lock change already covered by v3. Omit. The IME lock pair is a different issue. |
| [B07](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-keep-compositor-fullscreen/README.md) | winewayland-keep-compositor-fullscreen | yes | yes | wayland_surface_update_state_toplevel. Test click after compositor fullscreen and explicit exit. |
| [B08](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-captioned-not-fullscreen/README.md) | winewayland-captioned-not-fullscreen | yes | yes | wayland_win_data_get_config. Compare maximized captioned windows and genuine borderless fullscreen after B07. |
| [B09](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/win32u-ulw-keep-layered-surface/README.md) | win32u-ulw-keep-layered-surface | yes | yes | copy_layered_surface. Test alpha, stale pixels and resize at both scales. Shared win32u risk. |
| [B10](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-maximized-work-area/README.md) | winewayland-maximized-work-area | no | no | wayland_set_work_area, content origin, pointer and IME. Compare with A12–A14 on panels, tiled and secondary displays. Do not apply two geometry policies. |
| [B11](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/win32u-remote-swapchain-finish/README.md) | win32u-remote-swapchain-finish | yes | no | A18. Check GPU completion cost and compare with B01 alone. |
| [B12](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/win32u-swapchain-presenter-thread/README.md) | win32u-swapchain-presenter-thread | yes | no | Author [requires B03 v2](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/win32u-swapchain-presenter-thread/README.md). Dry application alone cannot validate it. Test producer, host and presenter exit separately from A19. |
| [B13](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-initial-toplevel-scale/README.md) | winewayland-initial-toplevel-scale | yes | yes | wayland_surface_initial_scale. Check floating first frame before preferred scale and subsequent output change. |
| [B14](https://github.com/Harvi654/winum/blob/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629/patches/candidates/winewayland-unmanaged-owned-popup/README.md) | winewayland-unmanaged-owned-popup | yes | no | Archived v1 of is_window_managed. Replaced by B04 in the stated PR order. Never stack both. |

## Next experiment

1. Review the [paired overlap](remote-order.md#paired-k1-observation)
   and [visibility](remote-order.md#quiet-visibility-result) observations.
   Both paired builds used the same RGB10 control on the test system.
   Next isolate producer loss and replacement, then menus and Vulkan in
   separate runs. Keep single-client ordering distinct from replacement.
2. Keep B11 and the presenter out of that comparison. Then add B11 and
   compare presentation latency and image identity. A19 needs its own
   matched ordering and handoff context.
3. Independently run the [software overlap and IME checks](integration-risks.md).
   The separate rect + B13 → B09 → B07 → B08 source check identifies
   a possible incremental sequence only. Build each step separately.
   Defer B02/B03, B04 and B10 until their competing behaviors are measured.
