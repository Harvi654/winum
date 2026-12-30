# Functions of msi.dll that did nothing

AI-assisted (Claude), original code, LGPL-2.1-or-later. **Candidate only**: `patches/series` is unchanged. Written on 2026-12-29 against
Wine 11.23 with the series of winum-11.23-2, at the maintainer's request, as the first two parts of the list in a static audit of `msi.dll`.
Measurements, the state of the whole list and what still differs from Windows: `docs/wine-repro/msi-stubs/`.

No program is known to fail because of these functions yet, except that the log of the SOLIDWORKS setup has the message about the type of an
expression 613 times. If that changes its result is not known.

## The patches, in this order

They come after `msi-related-products` and `msi-enum-components-speed`.

| Patch | What a program saw |
| --- | --- |
| `msi-where-types` | a query that compares a string with a number opened and found nothing; a `?` without a record crashed |
| `msi-enum-clients` | `MsiEnumClientsEx` returned "access denied"; `MsiEnumClients` left products out |
| `msi-product-elevated` | every product was "elevated", also one that does not exist |
| `msi-feature-usage` | the use of a feature was not counted and could not be read |
| `msi-provide-component` | `MsiProvideComponent` failed in every mode but one |
| `msi-source-list` | sources were not removed although the function reported success; new ones came twice and in the wrong order |
| `msi-feature-valid-states` | every feature could only be installed locally |
| `msi-verify-disk-space` | the function did not exist, a program that imports a program that imports it ended when it called it |
| `msi-file-costs` | `MsiGetFeatureCost` returned 0, or crashed for the parents; the space that existing files take was not known |
| `msi-out-of-disk-space` | an installation started on a disk that is too small, and failed in the middle |
| `msi-database-arguments` | a crash in `MsiDatabaseExport` and `MsiDatabaseMerge`, a query that never came back |
| `msi-last-error-record` | there was never a last error; a missing or damaged file had another result than on Windows |
| `msi-removed-feature-state` | a feature that was removed counted as advertised |
| `msi-rollback-installed` | when adding a feature failed, the whole product was unregistered |
| `msi-configure-feature` | `MsiConfigureFeature` switched the user interface on for the rest of the process |

`msi-source-list`, `msi-file-costs`, `msi-out-of-disk-space` and `msi-last-error-record` have a second version, and the last three patches are new, after a
**review by Codex** (2026-12-29, of `14a510d`). Every point with its measurement and the two that were rejected:
`docs/wine-repro/msi-stubs/review-2026-12-29.md`. A **second review** (of `53d8f1d`) led to a third version of `msi-out-of-disk-space` and of the tests of
`msi-last-error-record`: `docs/wine-repro/msi-stubs/review-2026-12-29-2.md`. This last change has not been read by a second assistant yet.
Trial builds with these patches: [TRIAL.md](TRIAL.md).

The tests of `msi-product-elevated`, `msi-feature-usage`, `msi-provide-component`, `msi-source-list` and the last three need the package from `msi-enum-clients`.
`msi-provide-component` needs the code of `msi-feature-usage`, `msi-out-of-disk-space` that of `msi-file-costs`.

## What a review should look at

- `msi-where-types` is the change that other programs can notice: a wrong query now fails when it is opened, as on Windows, where it only found
  nothing before. A custom action or a setup that never checks the result behaves as before. One query of Wine itself was wrong
  (custom actions of type 19); the others were read and compare the right types.
- `msi-out-of-disk-space` can stop an installation that went on before. The space comes from the sizes in the package, as on Windows. A folder that is
  a link to another disk is looked at on its own, because prefixes are often set up that way.
- `msi-out-of-disk-space` tells the volumes behind the folders of a drive apart by size and free space, because Wine has nothing better.
  When both are equal, the demands are added up and space that gets free counts only for its own folder, so it reports too much and not too little.
- `msi-rollback-installed` decides with the property `Installed` whether the product was there before.
- `msi-last-error-record` changes results: 110, 1631, 1619, 1624 and 161 for files where Wine had 1627 or the error of the system. Setups that only
  look for success do not notice. It is the largest patch; the reader for wrong statements only runs after the parser gave up.
- `msi-provide-component` can start an installation or a repair now.
- `msi-enum-clients` does not copy the state that Windows keeps for each thread; the reason is in the patch.
- The change of `MsiConfigureFeature` in `msi-provide-component` is a fault of its own, but the test needs both.

## Results

| Check | winum-11.23-2 with the earlier msi candidates | with these patches |
| --- | --- | --- |
| suite `db` | crash after 12 failures | 0 failures, 22330 tests |
| suite `msi` | crash after 52 failures | 0 failures, 5446 tests |
| suite `package` | 40 failures, with the last four tests a crash | 0 failures, 6542 tests |

All failures before are in the new tests. With only the first eight patches `db` never ends and `package` crashes after 56 failures. **L2:** paired run in a container (Ubuntu 24.04, software only, no display needed), x86_64 and i386, every
suite with its own prefix: `action`, `ancestor`, `automation`, `costing`, `db`, `format`, `install`, `maintenance`, `msi`, `package`, `patch`, `record`,
`selection`, `source`, `suminfo` have 0 failures with the patches. The todos are the same as without them, less one in `install` that `msi-file-costs` makes pass (a cost in
`custom.c`), and one more in `db` for the query with a minus.

**Windows 11, online clone** (10.0.26300.10251, 2026-12-29): the new tests pass, **4458 checks, 0 failures**, 64 and 32 bits.

**Windows 10, offline** (10.0.19045.6466, maintainer, 2026-12-29), the state before the review: 3400 checks, 3 failures, both architectures. All three are in the
tests of `msi-last-error-record`, where Windows 10 is different from Windows 11. The other patches of that state have **L1** with it, for the tests they
had then. The state after the first review: **4430 checks, 0 failures**, both architectures, **L1** for all patches here. Since then only the check of
two threads in `msi-last-error-record` has changed, and `msi-out-of-disk-space` for volumes behind folders, which that test does not reach.
The state after the second review: **4438 checks, 0 failures**, both architectures, and the measurements of the full drive (`measure9.c`) are the same as on
Windows 11. Results from the online Windows 11 are marked as that and do not count as L1 (maintainer, 2026-12-29).

The patches apply to the official source after the series and the earlier candidates with `--fuzz=0`. Each patch builds on
its own, on top of the ones before it.

## Open

- **Cross review** of the revised state by a second assistant.
- L0 and L2 in CI are done, 2026-12-29: [TRIAL.md](TRIAL.md#results).
- **L4:** SOLIDWORKS setup with CAM, Plastics, Marketplace, Inspection and Exchange, and an Inventor installation, because `msi.dll` is shared.
- The text of a custom action of type 19 has no test, it would need a message box.
