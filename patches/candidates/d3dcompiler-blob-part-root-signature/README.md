# Root signature blob part history

The [release patch][patch] is v2, included on 2026-12-10 for winum-11.23-2.

## Original v1 trial

The test targets Wine 11.23 and runs in the d3dcompiler_47 blob unit.
Its inputs and expected bytes come from the offline Windows 10
19045.6466 run described in the [measurement notes][measure]. The
`D3D_COMPILER_VERSION >= 47` guard limits the new checks to the
d3dcompiler_47 build. The new checks use strict
`ok()` so the missing extraction fails on the winum-11.23-1 baseline.
An x86-64 run on that build reported four failures (HRESULT and missing
output for each of the two inputs with RTS0) and zero skips. The plain
shader, flags and output signature controls passed.

L1 passed on Windows 10 build 19045.6466 on 2026-12-07. Each
architecture ran 24 checks with zero failures, todos or skips. The
candidate now selects RTS0 in d3dcompiler_47 and uses the existing
DXBC serializer. d3dcompiler_43 intentionally retains its vanilla Wine
behavior.

The `test-run/d3dcompiler-blob-part-root-signature` branch runs L0 and
paired L2 with the same base series and d3dcompiler_43/_47 tests on
both builds. Only the implementation differs. Run 47739276007 passed
on 2026-12-07 (L0, L2); the Claude cross review (no P1/P2) and the
maintainer's AutoCAD smoke test (L4) passed too. The outcomes are on
the [patch page][patch]. The extended DBCT measurement program and record are in the
[measurement directory][measure] (`measure-ext.c`, `dbct.md`).

To build a candidate runtime locally, check out
`test-run/d3dcompiler-blob-part-root-signature` in a separate worktree,
then run `bash scripts/build-wine.sh` there with the normal Wine build
dependencies. That worktree has the candidate in its test series.

Build the Windows L1 executables from the repository root with both
MinGW compilers available.

```bash
export L1_OUT=./out/d3dcompiler-root-signature-l1-v2
bash scripts/build-l1-d3dcompiler-root-signature.sh "$L1_OUT"
```

The optional second argument is a local copy of the official
`wine-11.23.tar.xz`. The script verifies the pinned SHA-256 in both cases.
In the offline Windows 10 VM, run from the directory with the two
executables.

```bat
ver | findstr /i /c:"Windows"
blob-l1-x86_64.exe blob | findstr /i /c:"tests executed" /c:"Test failed" /c:"Test skipped"
blob-l1-i686.exe blob | findstr /i /c:"tests executed" /c:"Test failed" /c:"Test skipped"
```

Return the filtered text. Each architecture must print a summary with
zero failures, todos and skips (v2: 36 tests executed; v1: 24). If a binary prints no summary, report
which architecture was affected.

[measure]: ../../../docs/wine-repro/d3dcompiler-blob-part-root-signature/README.md
[patch]: ../../../docs/patches/d3dcompiler-blob-part-root-signature.md

## v2 (2026-12-07)

The DBCT round measured that Windows 10 returns the first RTS0 section
when a container holds several; v1 returned `E_FAIL`. v2 adds three
two-section inputs to the test (built from the measured fixtures; they
fail on v1) and keeps the first section for this part only. Local Wine
11.23 with v2: 36 checks, 0 failures on x86-64 and i686. The paired run
for v2 (run 47784985905) passed L0/L2, and L1 passed on Windows 10
19045.6466 (36 checks per architecture, zero failures). Codex completed the v2 review. The maintainer verified v2 in AutoCAD
and checked Inventor with its own native compiler. See the [patch page][patch]
for the remaining measurement gaps.
