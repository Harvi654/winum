# Historical frame analyzer replay

From a Winum checkout with the [PR 14 object](https://github.com/Harvi654/winum/commit/eac71115ef7f4fd8d334d70876a4a6a5e5d4d629)
available, use Python 3 with Pillow and run

```sh
python3 -B docs/wine-repro/wayland-harness-review/replay.py
```

The replay checks the pinned analyzer digest before executing it in
a separate interpreter. All images are synthetic and temporary. No CAD
session, display, Wine prefix or compositor is involved. The rectangles
model frametest.c layout() with a 640×480 logical client at the origin,
a centered GL child half as wide, starting halfway down and ending 20
logical pixels above the bottom. These are exact synthetic pixels.

At both 100% and 125%, eac7111 accepted the valid case and rejected
green-only and full-stripe. It accepted all-blue, partial-stripe,
missing-center, overflow and lower-black. The replay exits 1 with
`mismatches=10` on this historical revision. This is a reproducer for
a defective check. It cannot certify a revised analyzer. Reuse fixtures()
with the revised analyzer and require zero mismatches plus a separate
capture-failure test. See the [review](../../compatibility/harness.md).
