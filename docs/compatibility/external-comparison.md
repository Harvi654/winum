# Which Wayland candidates need a new baseline?

[Inventory and IDs](inventory.md) · [Integration risks](integration-risks.md) · [Source map for 11.23](wine-11.23.md)

Keep the first foreign-child experiment on Winum 11.23-2. Changing Wine
at the same time would change visibility, GL routing and IME behavior.
For a future 12.0 rebase, start with the upstream visibility code, retest
Delete without A16 and confirm which GL path each control actually uses.
These are source findings. No patch has earned runtime validation here.

## Revisions and scope

| Input | Snapshot |
| --- | --- |
| Wine baseline | [11.23](https://github.com/wine-mirror/wine/tree/6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987) |
| Wine comparison | [12.0-rc3](https://github.com/wine-mirror/wine/tree/c8cb72863a2413b76c292ed9f2bd79cfcd1ecb32) and [master snapshot](https://github.com/wine-mirror/wine/tree/8233e7e4bd1561efabb57705300cf413f03c2f64) |
| Wine Staging | [Patch tree](https://github.com/wine-staging/wine-staging/tree/7f2b0278e9a7cba850e7756c5fc1b6bfbce3b575/patches) on [rc3](https://github.com/wine-staging/wine-staging/blob/7f2b0278e9a7cba850e7756c5fc1b6bfbce3b575/staging/upstream-commit) |
| Proton 11 | [Superproject](https://github.com/ValveSoftware/Proton/tree/e78e12322b45bb31e95420a98d41e9aa13c2c07f) → [Wine](https://github.com/ValveSoftware/wine/tree/957ac7cfa4f533fe995b3cccdddf9646b25f16f0) |
| Proton experimental 11 | [Superproject](https://github.com/ValveSoftware/Proton/tree/4a88e8aae00b5ced35461029bdbf19999dd521f4) → [Wine](https://github.com/ValveSoftware/wine/tree/99e19772ac5575219e0ec8fd2ba473742a7642b7) |
| Neutron Wine | [Patch tree](https://github.com/Nico-LaFoucate/neutron-wine/tree/b188e150ae25f51c3f633a54988dde2eef0b2e42/patches) |

To reproduce the scope, take the union of the last columns of the 36
`input` records in the [inventory replay](../wine-repro/wayland-inventory/README.md).
Split on commas, keep non-test C files and add `server/window.c`.
Compare those 20 paths byte for byte with Wine 11.23 and inspect the
relevant hunks. Nine paths changed at rc3. Only `win32u/message.c`
differs between rc3 and the master snapshot in this set (input-idle wait).
The Proton snapshots differ from one another in three of the 20 files,
all under win32u (sysparams, vulkan and window).

For patch trees count files with at least one matching destination in a
`+++ ` header after stripping an optional `a/` or `b/` prefix. Staging
matched 6 of 386 recursive `patches/**/*.patch` files. Neutron matched
237 of 583 direct `patches/*.mypatch` files. These counts locate files
for inspection. They say nothing about enabled patches, final application
order, generated code, headers, other modules or binary behavior.

## Three decisions for Wine 12

1. **Check the release patch for retirement.** The [Winum patch](../../patches/server-restore-ancestor-visibility.patch)
   and [rc3](https://github.com/wine-mirror/wine/blob/c8cb72863a2413b76c292ed9f2bd79cfcd1ecb32/server/window.c#L946-L955)
   walk ancestors and reject a minimized parent. The nine visibility
   checks changed by Winum also use the tree walk upstream (rc3 lines
   1321, 1861, 1994, 2165, 2199, 2879, 3049, 3180 and 3233).
   The helper signature and end-of-chain handling differ. Run the
   [existing test record](../patches/server-restore-ancestor-visibility.md)
   against unmodified rc3 first. Check visible child under hidden or
   minimized parent, restore, repaint and surface selection. An opaque
   sibling covering a visible child is a separate B02 case.
2. **Split A15 from A16.** The Wayland keyboard diff only changes Chinese
   language IDs. [ImeProcessKey](https://github.com/wine-mirror/wine/blob/c8cb72863a2413b76c292ed9f2bd79cfcd1ecb32/dlls/imm32/ime.c#L553-L575)
   now starts from the open flag. A16 uses active composition for
   Delete on a synthetic layout. An open IME with no composition
   distinguishes them. Compare closed, open idle and composing states
   with A15 held fixed and A16 absent first. Record the selected line,
   erase command, focus return and ordinary edit behavior. A successful
   translation probe alone previously left the AutoCAD line intact.
3. **Recheck GL routing before attributing a fix to B01.**
   [rc3 drawable selection](https://github.com/wine-mirror/wine/blob/c8cb72863a2413b76c292ed9f2bd79cfcd1ecb32/dlls/win32u/opengl.c#L2378-L2396)
   also considers visual mismatch and a different chosen surface format.
   [Flush](https://github.com/wine-mirror/wine/blob/c8cb72863a2413b76c292ed9f2bd79cfcd1ecb32/dlls/win32u/opengl.c#L1153-L1168)
   propagates updated target sizes. Log raw mode, requested and chosen
   formats, framebuffer creation, remote transport and parent generation.
   A framebuffer by itself cannot establish a foreign handoff.

## What to borrow as test cases

| Candidates | Source observation | Discriminating check |
| --- | --- | --- |
| A01, A03, A09, A17/B01, B02–B03 | [Proton placement](https://github.com/ValveSoftware/wine/blob/957ac7cfa4f533fe995b3cccdddf9646b25f16f0/dlls/winewayland.drv/wayland_surface.c#L607-L615) places the client above the parent. [Neutron restacking](https://github.com/Nico-LaFoucate/neutron-wine/blob/b188e150ae25f51c3f633a54988dde2eef0b2e42/patches/neutron-zzzzzzzzzzzzzi-winewayland-restack-all-client-subsurfaces.mypatch) supplements a bounded walk with clients attached to the parent. Winum v3 already allocates its [order list](../../patches/winewayland-client-subsurface-zorder.patch#L386-L427) dynamically. | Compare a shallow tree with over 64 siblings, then vary process ownership independently. Record missing HWND data separately from a missing order entry. |
| A18/B11, A19/B12 | [Neutron hidden GL swap](https://github.com/Nico-LaFoucate/neutron-wine/blob/b188e150ae25f51c3f633a54988dde2eef0b2e42/patches/neutron-zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-winewayland-gl-hidden-swap-nowait.mypatch) temporarily changes swap interval for a detached view. This cannot establish completion of a queued remote frame. | Hide, reveal without drawing, replace the parent, then destroy with a frame pending. Count acquired and released images per generation and time the producer separately. |
| A02, A10–A11, B13 | [Neutron rounding](https://github.com/Nico-LaFoucate/neutron-wine/blob/b188e150ae25f51c3f633a54988dde2eef0b2e42/patches/neutron-zzzzzzzzzzzv-winewayland-client-subsurface-edge-rounding.mypatch) treats scaled edges explicitly. The rc3 win32u Vulkan diff concerns imports of shared objects. | At 100% and 125% compare adjoining edges, negative origins, crop after quiet shrink and the first frame after output change. |
| A05–A08, B04, archived B14 | [Proton management](https://github.com/ValveSoftware/wine/blob/957ac7cfa4f533fe995b3cccdddf9646b25f16f0/dlls/winewayland.drv/window.c#L377-L404) checks activation and styles. [rc3](https://github.com/wine-mirror/wine/blob/c8cb72863a2413b76c292ed9f2bd79cfcd1ecb32/dlls/win32u/window.c#L2544-L2551) changes the owner hint. Neutron checks [sibling validity](https://github.com/Nico-LaFoucate/neutron-wine/blob/b188e150ae25f51c3f633a54988dde2eef0b2e42/patches/neutron-zzzzzzzzzzu-winewayland-owned-subsurface-sibling-validity.mypatch) and [parent teardown](https://github.com/Nico-LaFoucate/neutron-wine/blob/b188e150ae25f51c3f633a54988dde2eef0b2e42/patches/neutron-zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-winewayland-detach-orphaned-subsurfaces.mypatch). | Recreate the owner while a menu is visible. Verify every placement reference still belongs to the same parent. Include disabled dialogs and a captioned control. |
| A12–A14, B07–B08, B10 | [Neutron measured inset](https://github.com/Nico-LaFoucate/neutron-wine/blob/b188e150ae25f51c3f633a54988dde2eef0b2e42/patches/neutron-zzzzzzzm-winewayland-workarea-measured-inset.mypatch) uses maximized height as evidence. One height cannot identify a side panel. | Compare drag and button maximize, left and bottom panels, secondary output, fullscreen exit, restored edge hits and IME position without a supplied work rectangle. |
| A04, B05–B06, B09 | [rc3](https://github.com/wine-mirror/wine/blob/c8cb72863a2413b76c292ed9f2bd79cfcd1ecb32/dlls/win32u/window.c#L292-L303) excludes foreign windows from its local layered lookup and [changes pixel-format flags](https://github.com/wine-mirror/wine/blob/c8cb72863a2413b76c292ed9f2bd79cfcd1ecb32/dlls/win32u/window.c#L2419-L2425). Staging touches [mouse targeting and layered regions](https://github.com/wine-staging/wine-staging/tree/7f2b0278e9a7cba850e7756c5fc1b6bfbce3b575/patches/user32-Mouse_Message_Hwnd) and [activation](https://github.com/wine-staging/wine-staging/tree/7f2b0278e9a7cba850e7756c5fc1b6bfbce3b575/patches/user32-recursive-activation). | Separate alpha and hit testing from palette broadcasts. Retain the released cursor and scale fixes as controls. Check the IME lock pair independently. |
| A20–A22 | The selected Uniscribe and v6 EDIT files match 11.23 in rc3. Proton's v6 EDIT diff moves two capture calls. | Repeat DIM latency separately from exact-width wrapping and rectangle updates. Keep the isolated freeze open. |

## Independent review for Claude

Read AGENTS.md, the inventory and the [K1 analysis](integration-risks.md).
Use the inventory revisions, including PR 14 at eac7111. Review A01,
A03, A09 and A19 against released v3 and B01–B03, B11 and B12.
Trace ownership, replacement, lock order and release paths for hidden,
dropped and pending frames. Identify the smallest experiment separating
a missing foreign child from a stale client. For each finding give the
revision, file and lines, evidence, prediction and a result that would
disprove it. Report in Slovak. Read only. No builds, changes or contact
with contributors. This assignment carries no review credit until returned.
