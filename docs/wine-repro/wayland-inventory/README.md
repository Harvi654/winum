# Replaying the Wine 11.23 candidate inventory

[Inventory and IDs](../../compatibility/inventory.md)

From a Winum checkout with the historical Git objects and tag
`winum-11.23-1` available, point the script at a Wine Git repository with
the upstream `wine-11.23` tag. The script uses Python 3, Git and GNU patch.
It reads Git objects directly, including PR 14 head eac7111 and the
historical overlay commits e01445d, ac9f5f3 and 264edca. A shallow clone
may lack them. It does not fetch, switch either checkout or run a build.

```sh
python3 -B docs/wine-repro/wayland-inventory/replay.py /path/to/wine
```

The [assembly helper](https://github.com/Harvi654/winum/blob/9b6b87c/scripts/popup-trial.sh)
supplies historical sources. The trial manifest pins the first 21 tail
entries by SHA-256 prefix, including two release patches. The
[rect workflow](https://github.com/Harvi654/winum/blob/8190ece/.github/workflows/test-edit-rect.yml)
adds three more. The script prints input revisions, paths, full digests
and affected files. PR order is transcribed from the author's description.
B14 is checked only as a historical alternative.

The replay starts with candidate file paths and repeatedly includes all
files of intersecting release patches until the set stops growing. It
extracts those paths from Git in a temporary directory, applies intersecting
baseline patches in order, and checks the candidate sequences with
`--forward --fuzz=0`. Line offsets are permitted. Independent dry runs
leave each comparison base unchanged. A missing input or failed required
sequence invalidates the run. Individual blocked results are expected.

## Recorded source checks

- 49 paths in the closure. B01 and B11 match A17 and A18 byte for byte.
- B01–B13 applied together over the PR base. The fallback, wrap and rect
  sequence applied through A22.
- The release accepted B01+B11+B12, and separately A01+B01.
- Individual blocks on the release were B02, B03, B04, B06 and B10.
  On fallback they were B01–B04, B06, B10–B12 and archived B14.
- After rect plus B13, B09, B07 and B08 in that order, only B05 applied
  individually. It overlaps the released cursor fix and is not selected.

This is a textual check of touched sources. It neither regenerates the
server protocol nor checks unrelated files, compilation, ABI, runtime
correctness or pixel output. It gives no L0–L5 credit.
