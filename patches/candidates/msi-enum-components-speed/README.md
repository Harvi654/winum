# Listing the installed components takes minutes

AI-assisted (Claude), original code, LGPL-2.1-or-later. **Candidate only**: `patches/series` is unchanged. Written on 2026-12-29 against
Wine 11.23 with the series of winum-11.23-2, at the maintainer's request.

## Problem

"Modify" of the SOLIDWORKS Installation Manager stays at "Detecting client installations" for a long time. That it waits for this function is likely,
not proven. `MsiEnumComponentsEx` started from the beginning on each call, so the time grew with the square of the number.
Reproducer: `docs/wine-repro/msi-enum-components/` in the SOLIDWORKS repository.

## Results

| 1500 components | winum-11.23-2 | with the patch |
| --- | --- | --- |
| the whole list | 32.58 s | **0.30 s** |
| one call at the end | over 11 ms | 0.10 ms |

The time per call no longer grows. **L2:** Paired run in a container (Ubuntu 24.04, software only, no display needed): the published winum-11.23-2 with a rebuilt `msi.dll`, once without
and once with the patches; every suite with its own prefix and its own folder.
`action`, `format`, `install`, `msi`, `package`, `patch`, `source`: no new failures.
The existing `test_MsiEnumComponentsEx` covers what the function returns.

The patch also corrects the position for the second and later users. `docs/wine-repro/msi-stubs/components.c` makes components for the machine, a user, a user
without any and another user: **80 of 80** are returned, without the patch 70, the last user loses ten. No component comes twice. This is for Wine only,
the keys are made by the program.

## Open

- **Cross review** by a second assistant.
- **L1 on offline Windows 10.** Not run. Development may measure in a separate online clone of Windows 11 (maintainer, 2026-12-29); such
  results are marked as that and do not count as L1.
- **L0 in CI.** Here only the changed libraries were built, x86_64 and i386. The patches apply to the official source with the series
  before them, `--fuzz=0`.
- The marker for the page: the result does not change, only the time, so there is no new test to pass on Windows. `l3-only` with that reason
  is the maintainer's decision.
- **L4:** the time of "Detecting client installations" with SOLIDWORKS installed.
