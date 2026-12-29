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

Written down here with the run and the commit when there are any.
