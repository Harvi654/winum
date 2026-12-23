# K1 partial overlap measurement

[Experiment and interpretation](../../compatibility/remote-order.md) ·
[Build 51331197405](https://github.com/Harvi654/winum/actions/runs/51331197405)

The same executable draws two overlapping GL children, first in a
single process and then with a helper owning the green/blue child.
Keep the window visible at 100% scale. Move the pointer away and do
not interact. Each scene takes about nine seconds.

| Phase | Left strip | Overlap | Right control |
| --- | --- | --- | --- |
| green | green | green | red |
| raised | green | red | red |
| blue | blue | red | red |

These are predictions. Record the observed colors for both scenes,
especially any difference after blue. Output lists **overlap first**,
then strip and control. Desktop GetPixel reports BGR values. Red is
000000ff, green 0000ff00 and blue 00ff0000. ffffffff means unavailable.
A completed sequence only records progress and checks on geometry and
window order. An inaccessible or misleading desktop readback requires
independent compositor observations. Color reads alone cannot establish
the number of client surfaces or prove a missing placement.

## Windows 10 and 11

Extract a fresh copy of the verified measure.zip on each machine and
run run-measure.bat. Allow both architectures to finish. Return only
result-k1-x86_64.txt, result-k1-i686.txt and exitcodes.txt per OS along
with any observations. No Wine configuration is needed on Windows.

## Wayland with Winum 11.23-2

From this checkout use a writable directory with space for a runtime,
prefix and local traces. The launcher needs authenticated gh with
Actions read access, Python 3, GNU coreutils and tar with xz support.

```sh
bash docs/wine-repro/wayland-k1/run.sh "$CLIP_WORK"
```

Append --download-only for just the Windows bundle. The launcher pins
the artifact from f98f1fd and the published runtime by digest. Actions
artifacts expire after 30 days. A rebuild requires updating both
artifact ID and digest. An existing winum-11.23-2-x86_64.tar.xz under
the work directory is verified before reuse.

The script always creates a fresh trial directory, forces Wayland,
sets EmulateModeset only for order-helper.exe and confines wineserver
cleanup to the trial prefix. Share summary.txt and visible colors.
Keep raw traces local. Counts include both scenes and are routing hints
only. Correlate object lifetimes, actual host presents, placements and
parent commits before diagnosing K1. The launcher does not automate
compositor capture or infer a pass. N4 requires a separate experiment.
