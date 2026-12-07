# Root signature blob part candidate

The test targets Wine 11.23 and runs in the d3dcompiler_47 blob unit.
Its inputs and expected bytes come from the offline Windows 10
19045.6466 run described in the [measurement notes][measure]. The
offline VM did not have d3dcompiler_43. The new checks use strict
`ok()` so the missing extraction fails on the winum-11.23-1 baseline.
An x86-64 run on that build reported four failures (HRESULT and missing
output for each of the two inputs with RTS0) and zero skips. The plain
shader, flags and output signature controls passed.

The series currently adds the test. L1 requires the same test to pass
on the maintainer's offline VM with both architectures. Once the L1
output is back, use the existing DXBC serializer in the Wine fix and
run L0 and paired L2 on a `test-run/` branch. The pair must run the same
d3dcompiler tests with the same base series and vary the fix alone.

Build the Windows L1 executables from the repository root with both
MinGW compilers available.

```bash
export L1_OUT=./out/d3dcompiler-root-signature-l1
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
zero failures, todos and skips. If a binary prints no summary, report
which architecture was affected.

[measure]: ../../../docs/wine-repro/d3dcompiler-blob-part-root-signature/README.md
