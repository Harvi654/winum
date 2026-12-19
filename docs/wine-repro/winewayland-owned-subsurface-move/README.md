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

## Maintainer observations, 2026-12-19

83f958c on Windows 10 offline and on KDE Plasma 6 with 0f42b82,
x86_64 and i686. Both architectures agreed on each platform.
All four exits were zero. Bottom deltas were 0, 112 and 0, and both
hit tests were zero in every sample, including on Windows.

| Phase | Windows BGR above, below | KDE driver request for the list |
| --- | --- | --- |
| short | 00696969, 00696969 | none observed |
| grow | 00696969, 0050c800 | (0,-48)-(320,112) |
| move-quiet | 0050c800, 00696969 | no matching (0,-160)-(320,0) |

Windows retained strip activation and edit focus. Both were zero on KDE.
The maintainer saw only the strip over gray on KDE. GetPixel returned
CLR_INVALID throughout, which cannot identify what was on screen.
The missing position request is observable independently of the missing
green bitmap. Do not count a trace-only success as a visual pass.

## Alpha control

[Probe f200e72](https://github.com/Harvi654/winum/actions/runs/50505905218)
uses a 32-bit DIB. In split, left and right have identical RGB and high
bytes 0 and 255 respectively, with source alpha disabled. In opaque,
both halves have alpha 255 with AC_SRC_ALPHA enabled. The last phase
only moves that bitmap. Observe each phase for 1.8 seconds without input.
The window is shown before upload and starts at full height, so differences
between probes alone cannot establish an alpha bug. Compare the halves
within split. Use the same probe on both builds.

```bash
bash "$PROBE" bundle alpha
bash "$PROBE" candidate alpha
bash "$PROBE" move alpha
```

The last command needs the move trial package. Keep the original move
probe as a separate regression case.

### Alpha control results, f200e72

Both Windows 10 offline VM executables returned 0 with identical results.
Both KDE Plasma 6 runs on 0f42b82 returned 0 using only winewayland.drv
and had no protocol matches. Windows kept activation and edit focus in
all phases. Both indicators stayed zero on KDE. The KDE color readbacks
were CLR_INVALID, so the visual observations below are the maintainer's.

| Phase | Windows BGR left, right | Windows BGR above, below | KDE observation |
| --- | --- | --- | --- |
| split | 0050c800, 0050c800 | 00696969, 0050c800 | One square visible. Side not recorded. |
| opaque | 0050c800, 0050c800 | 00696969, 0050c800 | The other half appeared alongside it. |
| move-quiet | 0050c800, 0050c800 | 0050c800, 00696969 | Full rectangle stayed put. |

The window bottom delta was 112, 112 and 0 on both platforms. On KDE
both uploads sent (0,-48)-(320,112). Neither architecture sent the
final (0,-160)-(320,0). Use the opaque-to-move transition as the
visible position check, independent of the first frame's alpha issue.

Track source alpha separately. With AlphaFormat zero the Windows samples
agree despite different high bytes. Wine 11.23 NtUserUpdateLayeredWindow
uses SourceConstantAlpha and a fixed internal blend, then sets a
0xff000000 surface alpha mask. This is a lead for a separate win32u
investigation. The probe does not establish which backend is responsible.
Keep focus differences separate too.
