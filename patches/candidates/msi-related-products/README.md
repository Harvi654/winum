# Installed products are not found by their upgrade code

AI-assisted (Claude), original code, LGPL-2.1-or-later. **Candidate only**: `patches/series` is unchanged. Written on 2026-12-29 against
Wine 11.23 with the series of winum-11.23-2, at the maintainer's request.

## Problem

SOLIDWORKS CAM and Plastics end with a fatal error: they look for an installed SOLIDWORKS, version 34.0 to 34.9999.9999, and do not find
34.111.0011. Full record and packages of our own: `docs/wine-repro/msi-related-version/` in the SOLIDWORKS repository.

## Three faults, three patches, in this order

| Patch | Fault |
| --- | --- |
| `msi-related-products-enum` | only the first product of an upgrade code is looked at |
| `msi-related-products-version` | a limit above 255 in the minor version is cut to one byte: 9999 becomes 15. **This one stops CAM and Plastics** |
| `msi-related-products-unregister` | removing one product removes the entry of every product with the same upgrade code |

All are covered by `test_related_products` in `dlls/msi/tests/action.c`, which grows with each patch. It installs six small products.

## What a review should look at

An upgrade now finds, and removes, more old products than before, because all of them are looked at. That is what Windows does, but
it is the change that other programs can notice.

## Results

| Check | winum-11.23-2 | with the patches |
| --- | --- | --- |
| `test_related_products` on its own, x86_64 and i386 | 21 failures of 1147 | **0 of 1147** |
| packages of our own, 34.0000.0000 to 34.9999.9999 | not found | **found**, as on Windows |

**L2:** Paired run in a container (Ubuntu 24.04, software only, no display needed): the published winum-11.23-2 with a rebuilt `msi.dll`, once without
and once with the patches; every suite with its own prefix and its own folder.
`action` 21 failures before (all in the new test), 0 after. `automation`, `db`, `format`, `install`, `msi`, `package`, `patch`, `record`,
`source`, `suminfo`: 0 failures before and after, both architectures.

**Windows 11, online clone** (10.0.26300.10251, 2026-12-29): the test passes, **1147 checks, 0 failures**, 64 and 32 bits. It took three runs, and
two of them corrected our side:

1. Only one of the four products was installed. All packages had the same package code. The test was wrong.
2. Limits above 255 did not behave as the first version of the patch assumed. Windows combines the numbers, see below.
3. New rows and two more products (36.300.5 and 200.1.1) were computed from that rule and pushed before the run (`66ee14c`). All of them came
   out as predicted.

| Limit | in Windows |
| --- | --- |
| 34.260.0 | 35.4.0 |
| 34.9999.9999 | 39.15.9999 |
| 35.256.0 | 35.0.0 |
| 34.110.65548 | 34.111.12 |

Bits that do not fit are combined with the number before with *or*; adding them would give 36.0.0 in the third row.

The program is [`docs/wine-repro/msi-related-products/`](../../../docs/wine-repro/msi-related-products/README.md).

## Open

- **Cross review** by a second assistant.
- **L1 on offline Windows 10.** Not run. Development may measure in a separate online clone of Windows 11 (maintainer, 2026-12-29); such
  results are marked as that and do not count as L1.
- **L0 in CI.** Here only the changed libraries were built, x86_64 and i386. The patches apply to the official source with the series
  before them, `--fuzz=0`.
- **L4:** CAM and Plastics in the SOLIDWORKS Installation Manager; for Inventor an update that replaces an older product.
