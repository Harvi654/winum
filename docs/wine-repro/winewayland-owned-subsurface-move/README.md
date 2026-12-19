# Nested layered list, position-only move

[Windows bundle](https://github.com/Harvi654/winum/actions/runs/50504957504)
and [paired Wine trial](https://github.com/Harvi654/winum/actions/runs/50505100670).
At 100% scale leave the pointer still. A short green list grows down across
a white strip, then moves up without another bitmap. Observe whether its
bottom aligns with the strip immediately in the last phase. Only the last
phase tests the fix. GetPixel alone cannot verify the compositor output.

With CLIP_WORK set to the existing trial directory on /mnt/nvme, run from
the repository root. The first command just fetches and checks the bundle
for the Windows 10 offline VM. Run run-measure.bat in a fresh copy there.
Return both result files and exitcodes.txt.

```bash
export PROBE=docs/wine-repro/winewayland-owned-popup-placement/baseline.sh
bash "$PROBE" bundle move
bash "$PROBE" candidate move
bash "$PROBE" move move
```

The first argument selects the Wine package (candidate is popup v1,
move adds the new patch). The second selects the measurement. Each Wine
run creates a fresh prefix. Use the last command only once popup-move-wine
is available. For the later AutoCAD check use acad.sh move.
