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
missing-center, overflow and lower-black. The initial replay exited 1 with
`mismatches=10` on this historical revision. This is a reproducer for
a defective check. It cannot certify a revised analyzer. Reuse fixtures()
with the revised analyzer and require zero mismatches plus a separate
capture-failure test. See the [review](../../compatibility/harness.md).

## Expanded replay after independent review

The original 16-case result above is historical. Each scale now adds a
valid window at (10,4), a shifted child and an undersized child. The pinned
analyzer missed both additional defects at both scales, giving **14
mismatches in 22 cases**. Exit 0 means matching verdicts, 1 means a
completed comparison with mismatches, and 2 means INCOMPLETE (including
missing revision, dependency, bad output or execution error). Require the
final summary as well as the exit code.

To test a reviewed standalone replacement with the same argument and
output format, pass `--analyzer /path/to/analyze.py`. This executes that
file with local user permissions. Use only trusted code. The program
prints its SHA-256. A fresh capture still needs an independent live test.
