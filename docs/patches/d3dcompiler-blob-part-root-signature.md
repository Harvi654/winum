# d3dcompiler: Extract root signature blob parts

<!-- winum-test: l1 -->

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

Version 47 selects the RTS0 section and writes it into a standalone
DXBC through the existing serializer. This preserves the container
and checksum that the measured caller expects. The usual argument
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

| Level | Date and build | Result |
| --- | --- | --- |
| Test first | 2026-12-07, unpatched winum-11.23-1 x86-64 | Four expected assertion failures for the two inputs containing RTS0. Output signature, missing section, and flags controls passed. |
| L0 | 2026-12-07, Wine 11.23 full series | All patches applied with zero fuzz. The two-architecture build is in the [paired CI run][pair]. |
| DLL smoke | 2026-12-07, targeted Wine 11.23 build | Built the patched DLL for both architectures. With it loaded as builtin on x86-64, all 24 checks passed. The local i686 runner crashed on both runtimes before it could report checks. |
| L1 | 2026-12-07, offline Windows 10 19045.6466, d3dcompiler_47 | x86-64 and i686 each ran 24 checks with zero failures, todos, flaky results or skips. |
| L2 | 2026-12-07, Wine 11.23 full series with and without the fix | The [paired CI run][pair] covers both compiler DLLs and architectures. Results pending. |
| L4 | AutoCAD 2027.1.1 | Maintainer smoke test pending with the patched builtin, pinned vkd3d-proton, DirectX 12 and the same native concrt140 setup as round 2g. |

## Open points

Claude's cross review (2026-12-07,
[cross-review-2026-12-07.md](../wine-repro/d3dcompiler-blob-part-root-signature/cross-review-2026-12-07.md))
found no P1 or P2 defect; its P3 points: record the L0 build with the
CI result, note the unmeasured edges (two RTS0 sections, DXIL or
zero-checksum containers, `D3DStripShader` with
`D3DCOMPILER_STRIP_ROOT_SIGNATURE`), and move the AutoCAD notes to that
repository's `main`. The AutoCAD smoke test will check
orbit, ViewCube, F12, LINE and save/reopen and record the full graphics
setup.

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

[autocad]: https://github.com/Harvi654/Autodesk-AutoCAD-on-Linux/blob/topic/d3dcompiler-blob-part-root-signature/docs/graphics-dxvk-vkd3d.md#results
[measure]: ../wine-repro/d3dcompiler-blob-part-root-signature/README.md
[candidate]: ../../patches/candidates/d3dcompiler-blob-part-root-signature/README.md
[pair]: https://github.com/Harvi654/winum/actions/runs/47739276007
