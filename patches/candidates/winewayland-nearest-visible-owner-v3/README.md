# Owned windows follow their nearest visible owner, v3

Status: candidate, waits for review. Not in patches/series. In the trial build pr14-core-4. It replaces
[v2](../winewayland-nearest-visible-owner-v2/README.md), which stays as it was reviewed and has the other measurements. Goes on top of
krokosik's winewayland-unmanaged-owned-popup-v2 (pull request 14).

In plain words: a small window is glued to the sheet of its owner. If the owner gets a new sheet, the small window stayed
glued to the old one, which is thrown away. Now it is moved to the new one.

## Measured, 2026-12-26

[owners.c](../../../docs/wine-repro/winewayland-owned-shadows/README.md) `chain`, container, x86_64: main, panel and popup are visible, the panel is
active. Derived from the Wayland requests:

| step | v2 | v3 |
| --- | --- | --- |
| main hidden: the panel becomes a window of its own, with a new surface | **popup on the destroyed surface, not shown** | popup on the panel, shown |
| main shown again: the panel is a part of main again, with a new surface | **not shown, though all three windows are visible** | shown |

This was R40, a hypothesis from the source. `hidden` is as with v2.

The number for each surface is taken from our winewayland-client-subsurface-zorder. The release has that patch, the comparison with pull request 14
leaves it out. So the first half of the defect is not in the release.

## Open

- If main is hidden while the panel is **not** active, panel and popup stay parts of main and are not shown. Windows keeps
  owned windows visible in such a case (`hidden`, Windows 10 and 11). Seen with v2, v3 does not change that.
- The other open points of v2.

<!-- winum-test: l3-only: Wayland roles, no Windows counterpart -->
