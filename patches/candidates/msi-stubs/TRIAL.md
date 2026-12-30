# Trial builds with the msi candidates

Not a release. `patches/series`, `wine/version.env` and the published builds are unchanged; the names are `winum-11.23-2-trial-<variant>`.

| Variant | Patches |
| --- | --- |
| `msi` | the 90 of the series, `msi-related-products` (3), `msi-enum-components-speed` (1), `msi-stubs` (15): 109 |
| `msi-ntdll` | the same and `ntdll-short-name-extension` (1): 110 |

Two variants, so that a fault can be told apart: `ntdll` is used by every program, `msi` only by setups. When something goes wrong with
`msi-ntdll`, try `msi`, then winum-11.23-2.

`scripts/make-trial.sh` puts the candidates at the end of the series in a copy of the repository, `.github/workflows/build-msi-trial.yml` builds both, each
with its complete source, and keeps them as artifacts for 30 days. `scripts/check-trial.sh` then runs the programs that also ran on
Windows in a new prefix. The job `l2` runs Wine's tests of msi, kernel32 and ntdll with the series alone and with `msi-ntdll`, and compares them.
`tests-first/` here has the CostFinalize check of `patches/tests-first/` for the place it has after the candidates; the lines it adds are the same,
and `make-trial.sh` checks that. When the candidates go into the series, it replaces the other one.

## Use

- **Only on copies of prefixes.** The short names of files with an extension change, and a prefix that has stored new ones does not find
  them after going back to an older Wine.
- Compare with winum-11.23-2 on another copy of the same prefix, with the same graphics setup, and write that down.
- To look at (L4): SOLIDWORKS Installation Manager "Modify" and its time, CAM, Plastics, Marketplace; Inventor: start, part, assembly, drawing, save and
  open again; a first installation, a repair and a removal; a prefix from before.

## Results

[Run 52629386909](https://github.com/Harvi654/winum/actions/runs/52629386909), commit `ade9b1d`, 2026-12-29. The artifacts are there until 2027-01-28, for
signed-in users.

| Variant | Patches | Archive | SHA-256 |
| --- | --- | --- | --- |
| `msi` | 109 | `winum-11.23-2-trial-msi-x86_64.tar.xz` | `750864a6e1a04fdbcfc19e20d1299b6f478674b5a0d909b7773d521b68cc5deb` |
| `msi` | | `winum-11.23-2-trial-msi-source.tar.xz` | `fb0cdc39a80f77bee1c70bd3c9491117493a7546604a43f7b24040f64ea6ba7c` |
| `msi-ntdll` | 110 | `winum-11.23-2-trial-msi-ntdll-x86_64.tar.xz` | `48ca23809d92ace19559c7d7a928df90212268bd3553a04788b5dd109066c473` |
| `msi-ntdll` | | `winum-11.23-2-trial-msi-ntdll-source.tar.xz` | `c9085f7d5bd556682f332582a95a20ea8fd31e0da9e7e4ed6e1b32d2a74f6496` |

The digests are those the build job printed. **L0:** both variants build completely from the official source, x86_64 and i386, all patches with `--fuzz=0`.

`check-trial.sh`, the finished builds in a new prefix, x86_64 and i686 the same:

| Program | `msi` | `msi-ntdll` |
| --- | --- | --- |
| `msi-stubs/l1.c` | 4460 checks, 0 failures, 0 skipped | the same |
| `msi-related-products/l1.c` | 1147 checks, 0 failures, 0 skipped | the same |
| `ntdll-short-names/aliases.c` | 6 failures, as it must be without the patch | 0 failures |

**L2:** msi, ntdll and kernel32, 150 units, the series alone against `msi-ntdll`. No new failure in msi and kernel32, both architectures. One unit is listed as a
regression, and the job `compare` is red because of it: `ntdll.i386.exception`, `exception.c:11701`, `11755` and `11758`, four times each.

- They check the upper halves of the YMM registers in `GetThreadContext()` for the current thread. The patch for `ntdll` changes only the search for files in
  folders (`dlls/ntdll/unix/file.c`).
- The same three failures were there before this patch existed: in vanilla Wine 11.20 as `exception.c:11628`, `11682` and `11685`
  ([2026-11-08](../../../docs/wine-repro/l2-series-2026-11-08.md)), and in
  [run 42815100059](../../../docs/wine-repro/l2-all-2-2026-11-10/README.md) they are listed as "fixed". They come and go between runs, see
  [the page of the XState patch](../../../docs/patches/ntdll-locate-xstate-feature-enabled.md#winum-1123-1-2026-11-30).
- The job was run again: the same three failures, only on the side of the trial again. The two sides are on different computers, so that proved nothing yet.
- **Measured in pairs on one computer** ([run 52654369339](https://github.com/Harvi654/winum/actions/runs/52654369339), 2026-12-30): the finished builds
  `msi` (without the patch) and `msi-ntdll` (with it) ran the unit in turns, 20 times each, on six runners. **The patch makes no difference, the processor does:**

| Processors | i386, without the patch | i386, with it |
| --- | --- | --- |
| 3 runners without AVX-512 (EPYC 7763 twice, EPYC 9V74) | the three failures in 60 of 60 | in 60 of 60 |
| 3 runners with AVX-512 (EPYC 9V74 twice, Xeon 6973P-C) | 0 of 60 | 0 of 60 |

  x86_64 has none of the three. A single check there (`exception.c:4815` or `4899`) failed at times, on both sides alike. So L2 has no new failure that the patch
  causes. `scripts/pairs-ntdll-exception.sh` runs the pairs.

Two runs before this one gave no result: in 52622931480 the CostFinalize test did not apply behind the candidates, and in 52623451501 GCC 16 refused
a parameter of the wrong type in the new msi tests. Both were faults of the tests, not of the libraries.

## What these builds cannot show

- **They have no Wayland candidates.** Of winum-11.23-2 itself it is expected that the pages of the SOLIDWORKS Installation Manager stay empty on
  Wayland; they were drawn with the trial `step3-edge`. "Modify" needs a build that has both, see below. Libraries cannot be put from one build into the other: the Wayland
  candidates change the protocol between `ntdll` and the server.
- The SOLIDWORKS installer keeps the build of a prefix in its record. Its command `duplicate` makes a copy that uses another one (since 2026-12-30).
- Inventor can be tested with them as they are.

## With a Wayland trial: `msi-step14`

For the SOLIDWORKS Installation Manager (maintainer, 2026-12-30). `step14` as `topic/compatibility-guide` builds it, commit `a7605ab`, 150 patches, and after
them the 20 of `msi-ntdll`: 170, all with `--fuzz=0`. No file is changed by both parts. `scripts/make-step-trial.sh` puts it together from the two
branches and leaves both as they are:

```bash
bash scripts/make-step-trial.sh step14 a7605abbf5b203bb21230b8ae05f3bf1245f6b36 /a/new/folder
```

[Run 52647498165](https://github.com/Harvi654/winum/actions/runs/52647498165), 2026-12-30, from `test-run/msi-step14` at `1164a43`. That branch is only there
for this build and can be deleted, as the maintainer wants; the command above, run on `8cf3b77`, makes the same tree again (checked). The artifact `winum-trial-msi-step14` is there until 2027-03-30.

| File | SHA-256 |
| --- | --- |
| the artifact (zip) | `ab921aa1f98542229382c199e4c0d96635181ccfb5558e7dab3008d48edae57b` |
| `winum-11.23-2-trial-msi-step14-x86_64.tar.xz` | `a7995e082099b2dbc967875543cd57b7d12dad693eeb3c98ae9d80121ee8b98f` |
| `winum-11.23-2-trial-msi-step14-source.tar.xz` | `eb1ecfdf81280c763ed8f05c3709a381614ac0b4073c075854fa09091a40134a` |

`check-trial.sh`, x86_64 and i686: `msi-stubs/l1.c` 4461 checks, `msi-related-products/l1.c` 1147, `aliases.c`, 0 failures each. Wine's own tests were not run
with this build, and `step14` had not run in a CAD program when it was made: something that is drawn wrong need not come from the msi patches.
