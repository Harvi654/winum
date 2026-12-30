# The short name of a file changes with its extension

AI-assisted (Claude), original code, LGPL-2.1-or-later. **Candidate only**: `patches/series` is unchanged. Written on 2026-12-29 against
Wine 11.23 with the series of winum-11.23-2, at the maintainer's request.

## Problem

3DEXPERIENCE Marketplace fails with 1627: its library is registered by its short path and replaces `.dll` by `.tlb` to find its type library.
In Wine the two short names have different letters. Full record: `docs/wine-repro/short-names/` in the SOLIDWORKS repository.

## The patch

- An extension that the short name keeps in full is left out of the hash.
- Longer or invalid ones stay in it: `.htm` and `.html` would otherwise get the same short name.
- **A short name of the former kind still opens its file.** Installed programs have such paths in the registry, and a prefix must survive the
  update. Names without an extension, `Program Files` for example, do not change at all.
- **v2, after a review (2026-12-29):** the former name of one file can be the present name of another. The present names win, a former name counts only
  when no file has it as its present one. `FindFirstFile` and `GetLongPathName` know the former names too.
  See `docs/wine-repro/msi-stubs/review-2026-12-29.md`, point 01.

## What a review should look at

- A path stored before the update that is now the present name of another file opens that other file. This cannot be avoided when former names are
  accepted. The hash has 15 bits, so two files can have the same present name, as in vanilla Wine.
- Two files can have had the same former name. Then the first one in the order of the folder is opened, **as before the patch**, and `FindFirstFile` and
  `GetLongPathName` now name the same file, which they did not. Refusing the name would break paths that work
  (`docs/wine-repro/msi-stubs/review-2026-12-29-2.md`, point D).
- Whether the former names should be accepted, and for how long. It costs a second hash for each long name in a folder, only when a name
  with `~` in the fifth place is looked for.
- Programs that compare a stored short path with a new one, as text, will see a difference for files with an extension.

## Results

| Check | winum-11.23-2 | with the patch |
| --- | --- | --- |
| `test_short_name_extension` in `dlls/kernel32/tests/path.c`, x86_64 and i386 | 6 failures | **0** |
| `test_short_name_files`, the same suite, x86_64 and i386 | - (2 failures with v1) | **0** |
| `docs/wine-repro/ntdll-short-names/aliases.c` | - (12 failures with v1) | **0** |
| our package that registers a library by its short path | fails | **installs** (repeated with v2) |
| a former short name (`A_LO~KL4.DLL`) with the patched Wine | - | **opens the file** |
| a new short name (`A_LO~3T3.DLL`) with the Wine before the patch | not found | - |

The last two rows were checked with v1 by hand in one prefix, there is no Wine test for them. The last one means: a prefix that stored new short
paths and goes back to an older Wine does not find those files.

**L2:** kernel32 `path`, `file` (both architectures), `module`, `volume`, ntdll `directory`, `file` (x86_64), and the msi suites: no new failures.

**Windows:** `LONGNA~1.DLL` and `LONGNA~1.TLB`, `~1` and `~2` for `.htm` and `.html`, measured with a program of our own on
2026-12-28. The first test passes on Windows 11 (online clone, 10.0.26300.10251, 2026-12-29): 48 checks, 0 failures, 64 and 32 bits. `aliases.c` does
what the second one does and has 0 failures there, 64 and 32 bits.

**L1**, offline Windows 10 (10.0.19045.6466, maintainer, 2026-12-29): `test_short_name_extension`, 48 checks, 0 failures, both architectures. `aliases.c`, which
does what the second test does, has 0 failures there too, both architectures.

## Open

- **Cross review** by a second assistant.
- L0 and L2 in CI are done, 2026-12-29: [TRIAL.md](../msi-stubs/TRIAL.md#results). One unit of ntdll failed there; measured in pairs, it fails the same without this patch, on processors without AVX-512.
- **L4:** Marketplace in the SOLIDWORKS Installation Manager; Inventor and AutoCAD in an existing prefix, because `ntdll` is shared.
