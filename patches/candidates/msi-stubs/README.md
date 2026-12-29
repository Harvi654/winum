# Functions of msi.dll that did nothing

AI-assisted (Claude), original code, LGPL-2.1-or-later. **Candidate only**: `patches/series` is unchanged. Written on 2026-12-29 against
Wine 11.23 with the series of winum-11.23-2, at the maintainer's request, as the first part of the list in a static audit of `msi.dll`.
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
| `msi-verify-disk-space` | the function did not exist, a program that imports it ended when it called it |

The tests of `msi-product-elevated`, `msi-feature-usage`, `msi-provide-component` and `msi-source-list` need the package from `msi-enum-clients`.
`msi-provide-component` needs the code of `msi-feature-usage`.

## What a review should look at

- `msi-where-types` is the change that other programs can notice: a wrong query now fails when it is opened, as on Windows, where it only found
  nothing before. A custom action or a setup that never checks the result behaves as before. One query of Wine itself was wrong
  (custom actions of type 19); the others were read and compare the right types.
- `msi-provide-component` can start an installation or a repair now.
- `msi-enum-clients` does not copy the state that Windows keeps for each thread; the reason is in the patch.
- The change of `MsiConfigureFeature` in `msi-provide-component` is a fault of its own, but the test needs both.

## Results

| Check | winum-11.23-2 with the earlier msi candidates | with these patches |
| --- | --- | --- |
| suite `db` | crash after 12 failures | 0 failures, 20540 tests |
| suite `msi` | crash after 52 failures | 0 failures, 4980 tests |
| suite `package` | 40 failures | 0 failures, 5038 tests |

All failures before are in the new tests. **L2:** paired run in a container (Ubuntu 24.04, software only, no display needed), x86_64 and i386, every
suite with its own prefix: `action`, `automation`, `db`, `format`, `install`, `msi`, `package`, `patch`, `record`, `source`, `suminfo`
have 0 failures with the patches and the same number of todos as without them.

**Windows 11, online clone** (10.0.26300.10251, 2026-12-29): the new tests pass, **902 checks, 0 failures**, 64 and 32 bits.

The patches apply to the official source after the series and the earlier candidates with `--fuzz=0`. Each patch builds on
its own, on top of the ones before it.

## Open

- **Cross review** by a second assistant.
- **L1 on offline Windows 10.** Not run. Results from the online Windows 11 are marked as that and do not count as L1 (maintainer, 2026-12-29).
- **L0 in CI.** Here only `msi.dll` and its tests were built.
- **L4:** SOLIDWORKS setup with CAM, Plastics, Marketplace, Inspection and Exchange, and an Inventor installation, because `msi.dll` is shared.
- The text of a custom action of type 19 has no test, it would need a message box.
