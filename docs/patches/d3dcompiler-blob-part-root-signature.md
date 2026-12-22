# d3dcompiler: Extract root signature blob parts

<!-- winum-test: l1 -->

*In `patches/series` since 2026-12-10, v2, for winum-11.23-2; history in [`patches/candidates/d3dcompiler-blob-part-root-signature/`](../../patches/candidates/d3dcompiler-blob-part-root-signature/README.md).*

## Problem

AutoCAD 2027.1.1 freezes while orbiting in DirectX 12 with
vkd3d-proton 3.0.1-winum-1. Once the separate Concurrency Runtime issue
is out of the way, vkd3d-proton asserts that a root-parameter index is
beyond the signature's parameter count. In the diagnostic build that
skipped invalid bindings, the GPU reset.

The maintainer saw `acad.exe` load Wine's builtin system32
d3dcompiler_47 alongside AutoCAD's own copy in a different directory.
Wine's `check_blob_part` did not recognize `D3D_BLOB_ROOT_SIGNATURE`, so
`d3dcompiler_get_blob_part` found no sections and returned `E_FAIL`.
AutoCAD then built a smaller signature that did not match its shader.
The native compiler substitution in round 2g removed the assertion and
restored orbit, ViewCube, dynamic input, and save/reopen.

## Change

Version 47 selects the first RTS0 entry in directory order and writes
a standalone DXBC with its own checksum through the existing serializer.
Windows returned the first section in the measured fixtures. Directory
order and physical order agreed in those fixtures. The v2 patch header
overstates the evidence for Windows when the two orders differ. The usual argument
validation still rejects nonzero flags. When the input contains no
RTS0 section, there is nothing to extract. Root signatures arrived with
Direct3D 12 and d3dcompiler_47. The implementation and the new checks
in the shared test source are gated by `D3D_COMPILER_VERSION >= 47`.
d3dcompiler_43 was not measured and intentionally retains its vanilla
Wine behavior.

## Reproducing and measuring

The AutoCAD investigation used `+loaddll` and the existing d3dcompiler
diagnostic to identify the builtin call. The native DLL substitution
was a black-box comparison in the AutoCAD test prefix. A synthetic
offline probe measured the Windows API with only original HLSL.
See the [AutoCAD results][autocad], [MEASURE commands][measure], and
[candidate instructions][candidate].

## Validation

The initial rows describe v1. The release series uses v2, SHA-256
`eb38f115e56aa4e9bb0182e91257215291a9a6d4bbb1c76c58b2598f55218fff`.
The v2 L4 row records the graphics setup and application results.

| Level | Date and build | Result |
| --- | --- | --- |
| Test first | 2026-12-07, unpatched winum-11.23-1 x86-64 | Four expected assertion failures for the two inputs containing RTS0. Output signature, missing section, and flags controls passed. |
| L0 | 2026-12-07, Wine 11.23 full series, [paired CI run][pair] | Passed. On `test-run/d3dcompiler-blob-part-root-signature` (`40f2bfd`), the full series with the candidate (SHA-256 `b822657b...`, identical to the candidate file) applied with `--fuzz=0` to the SHA-256-verified tarball and built for x86-64 and i386 in both jobs. |
| DLL smoke | 2026-12-07, targeted Wine 11.23 build | Built the patched DLL for both architectures. With it loaded as builtin on x86-64, all 24 checks passed. The local i686 runner crashed on both runtimes before it could report checks. |
| L1 | 2026-12-07, offline Windows 10 19045.6466, d3dcompiler_47 | x86-64 and i686 each ran 24 checks with zero failures, todos, flaky results or skips. |
| L2 | 2026-12-07, Wine 11.23 full series with and without the fix, [paired CI run][pair] | Passed. Both variants ran the same test sources; only the implementation differed. All 20 units (`asm`, `blob`, `hlsl_d3d11`, `hlsl_d3d9`, `reflection` of d3dcompiler_43 and d3dcompiler_47, x86-64 and i386) finished on both sides. `d3dcompiler_47` `blob`: 4 failures to 0 on each architecture (4 more checks counted); every other unit 0 to 0. No new failure line, no new skip (checked by the run's compare step). |
| L4 | 2026-12-07, AutoCAD 2027.1.1, DirectX 12 | Passed (maintainer's report): the patched builtin d3dcompiler_47 works correctly in AutoCAD. See the v2 run below for the full setup. |
| DBCT | 2026-12-07, round 2 | Extended MEASURE (26 cases) measured on Windows 10 19045.6466 (x86-64, i686) and on local Wine 11.23 baseline and v1. One defect in v1: with several RTS0 sections Windows returns the first, v1 failed. Five other differences are pre-existing or outside the patch. See [dbct.md][dbct]. |
| v2 test first | 2026-12-07, local Wine 11.23 + series + v1 | The three new two-RTS0 cases fail (6 failures, both architectures). |
| v2 local | 2026-12-07, local Wine 11.23 + series + v2 | 36 checks, 0 failures, x86-64 and i686. The DBCT program's two-RTS0 results now match Windows byte for byte; every single-RTS0 result is identical to v1. |
| v2 L0/L2 | 2026-12-07, [run 47784985905][pair2] (`test-run` commit `f688b14`) | Passed. Full series + v2 applied with `--fuzz=0` and built for both architectures. Baseline = the same patch reduced to its test hunk. All 20 d3dcompiler_43/_47 units finished; `d3dcompiler_47` `blob` 10 failures to 0 on each architecture (10 more checks counted), every other unit 0 to 0, no new failure or skip. |
| v2 L1 | 2026-12-07, offline Windows 10 19045.6466, d3dcompiler_47 | Passed: x86-64 and i686 each ran 36 checks with zero failures, todos, flaky results or skips. |
| v2 cross review | 2026-12-07, Codex, commits `2cd32d0`, `723a3b0`, `f688b14` | No blocking defect. Two P2 gaps in the measurement (directory vs physical order of several RTS0; input buffer integrity) and one P3 wording point; see [cross-review-v2-2026-12-07.md][review2]. |
| v2 L4 | 2026-12-07, Build Wine [run 47797126467][trial2] (`f688b14`, winum-11.23-1 series + v2) | Build passed; artifact `winum-11.23-2-binary` (zip SHA-256 `bc3f0eb8...`), `winum-11.23-2-x86_64.tar.xz` SHA-256 `067d2317b5f24aeb1703d0c2d67a35aa47fdf192b58e0b4adddb015f93173e9a`; the build log lists the patch in the applied series. **Passed** (maintainer, 2026-12-07, on copies of the prefixes). AutoCAD 2027.1.1: GRAPHICSCONFIG DirectX 12, vkd3d-proton 3.0.1-winum-1 with DXVK 2.7.1's `dxgi`, `concrt140=native,builtin`, RX 9060 XT, RADV / Mesa 26.3.1; `+loaddll` shows `system32\D3DCOMPILER_47.dll: builtin`, 0 root-signature FIXMEs, asserts, device-lost or stub exceptions; orbit, ViewCube, dynamic input (LINE, CIRCLE), save/reopen and restart work. Inventor 2027: Graphics Driver DirectX 12; it loads its own `Bin\D3DCOMPILER_47.dll` (native), so this confirms only that v2 changes nothing there; part, assembly, save/reopen and restart work, 0 errors of the kinds above. |

## Review history and open points

Claude's cross review (2026-12-07,
[cross-review-2026-12-07.md](../wine-repro/d3dcompiler-blob-part-root-signature/cross-review-2026-12-07.md),
revision `63a68a8`) found no P1 or P2 defect. Its P3 points: the L0
row is now recorded with the CI result; the AutoCAD notes were
fast-forwarded into that repository's `main` (2026-12-07); the
unmeasured edges (two RTS0 sections, DXIL and zero-checksum containers,
`D3DStripShader` with `D3DCOMPILER_STRIP_ROOT_SIGNATURE`) were investigated in the DBCT round below; the doubled spaces in the L1 script
are cosmetic and left as they are.

The candidate is the pilot of [Deep Behavioral Conformance
Testing](../dbct.md). Its record, with the impact analysis, the
test-to-branch map, the new measurements and the remaining unknowns, is
[dbct.md][dbct]. Round 2 found one defect (several RTS0 sections), fixed in v2.
The cross review above covers v1 (revision `63a68a8`) only; v2 has L0/L2,
L1 and Codex's cross review ([cross-review-v2-2026-12-07.md][review2]).
The measured single-RTS0 results were unchanged. The maintainer
completed L4 with run 47797126467 before v2 entered the series.
The directory-order and input-integrity follow-ups remain open.

## WineHQ bug report draft

AutoCAD 2027.1.1 running in DirectX 12 calls the builtin
d3dcompiler_47's `D3DGetBlobPart` for `D3D_BLOB_ROOT_SIGNATURE` on a
compiled shader. Wine 11.23 returns `E_FAIL` even though the input
contains RTS0. AutoCAD draws with signatures that omit parameters the
shader uses, and orbit fails.

In an offline Windows 10 test, d3dcompiler_47 returned a new 92-byte
DXBC containing the original 48-byte RTS0 section. A root-only input
returned the same 88-byte DXBC. A shader with no section returned
`E_FAIL`; flags 1 returned `D3DERR_INVALIDCALL`. The attached synthetic
reproducer compiles an original HLSL shader and compares the two
returned containers. It uses no AutoCAD data.

[autocad]: https://github.com/Harvi654/Autodesk-AutoCAD-on-Linux/blob/main/docs/graphics-dxvk-vkd3d.md#results
[measure]: ../wine-repro/d3dcompiler-blob-part-root-signature/README.md
[candidate]: ../../patches/candidates/d3dcompiler-blob-part-root-signature/README.md
[pair]: https://github.com/Harvi654/winum/actions/runs/47739276007
[pair2]: https://github.com/Harvi654/winum/actions/runs/47784985905
[dbct]: ../wine-repro/d3dcompiler-blob-part-root-signature/dbct.md
[review2]: ../wine-repro/d3dcompiler-blob-part-root-signature/cross-review-v2-2026-12-07.md
[trial2]: https://github.com/Harvi654/winum/actions/runs/47797126467
