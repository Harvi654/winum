# Cross-review: d3dcompiler root signature blob part

Date: 2026-12-07. Reviewer: Claude. Patch author: Codex.
Documentation only; nothing in the patch, test or scripts is changed.

**Verdict:** the fix is correct and as small as it can be. It selects the
`RTS0` section for `D3D_BLOB_ROOT_SIGNATURE` and lets the existing code
serialize it, which is exactly what Windows returned in the measurement.
It is limited to `d3dcompiler_47`, and `_43` stays as in vanilla Wine.
I found no P1 or P2 defect. Ready for `patches/series` once the paired
CI run is green (L0, L2) and the maintainer's AutoCAD smoke test (L4)
passes. The P3 points below are not blockers.

## Inputs

Reviewed `topic/d3dcompiler-blob-part-root-signature` at
`63a68a849f38ffb06c3a1c6a00362262fb9daef5`. Patch SHA-256:
`b822657b103e81df23f69e33cb254138ca0e2ced012a551d4c504b34001a18fe`.
Wine context: upstream `wine-11.23`, `dlls/d3dcompiler_43/blob.c`.

**Read in full:** the patch (header, `blob.c`, `d3dcompiler_private.h`,
test); the candidate README and `series`; the patch page;
`docs/wine-repro/d3dcompiler-blob-part-root-signature/README.md` and
`measure.c`; `scripts/build-l1-d3dcompiler-root-signature.sh`; the
AutoCAD repository's `topic/d3dcompiler-blob-part-root-signature` diff
(`docs/graphics-dxvk-vkd3d.md`). **Not read:** the logs of the paired CI
run (still running when this was written). I also wrote the AutoCAD
diagnosis this patch follows from (rounds 1-2h), so I am not independent
of the problem statement - only of the patch.

## What was checked

- **Reachability.** Wine 11.23 rejects parts above
  `D3D_BLOB_DEBUG_NAME` (and below `D3D_BLOB_TEST_ALTERNATE_SHADER`), so
  `D3D_BLOB_ROOT_SIGNATURE` (just below `DEBUG_NAME`) already reaches
  `check_blob_part`. That matches the two FIXMEs AutoCAD produced
  (`check_blob_part` and `d3dcompiler_get_blob_part`). The patch handles
  the part in both switches; no change to the range check is needed.
- **Behaviour against the measurement.** The second switch needs exactly
  one section, and with one section the part goes through the DXBC
  serializer (only debug info, legacy and XNA return raw data). That
  gives: shader with RTS0 → a new one-section DXBC (92 bytes), root-only
  input → the same 88 bytes, no RTS0 → no section → `E_FAIL`. The flags
  check runs before any part handling → `D3DERR_INVALIDCALL`. All four
  measured rows are reproduced by the existing code paths; the exact
  bytes (including the container checksum) are compared by the test.
- **Version gate.** Both hunks in `blob.c` and the new test sit under
  `D3D_COMPILER_VERSION >= 47`; `_43` and `_46` build the same source
  without them. `TAG_RTS0` is new in `d3dcompiler_private.h` (the
  neighbouring tags show it was absent). Unconditional, which is fine.
- **Test.** 8 cases; S_OK cases make 4 checks each (hr, blob, size,
  bytes), the others 2: 4×4 + 4×2 = 24, matching the reported count.
  Strict `ok()`, no `todo_wine`; the 4 failures on the unpatched build
  are the hr and blob checks of the two RTS0 cases, as expected. The
  output-signature controls make sure the change does not touch other
  parts.
- **Fixtures and clean room.** All inputs are compiled in the offline VM
  from the reproducer's own HLSL (`CBV(b0)`, one cbuffer, one pixel
  shader); expected outputs are what Windows returned. The shader
  fixtures contain the compiler's creator string in `RDEF`, as compiled
  shaders in existing Wine tests do; no Microsoft code or data beyond
  the compiler's output for our source.
- **Patch header.** `From: Harvi654`, Wine-style subject, AI-assisted
  (Codex) / original code / LGPL / not submitted, measured Windows
  behaviour, why it is limited to `_47`, dated `v1`. Complete.
- **L1 build script.** Downloads the pinned Wine tarball and verifies it
  with `wine_verify_tarball` before extracting; extracts only four files;
  applies only the test hunk with `--fuzz=0`; builds the one test
  function with `-Werror`; refuses an existing output directory; cleans
  its temporary directory. Nothing else is downloaded or run.

## Findings (P3, non-blocking)

1. **L0 row is ahead of the CI run.** The patch page says L0 passed
   ("All patches applied with zero fuzz") and points at the paired run
   for the two-architecture build, which was still running. Record the
   build result with the run's outcome before moving the patch into
   `patches/series`.
2. **Unmeasured edges, same as Wine's other parts.** Two `RTS0` sections
   give `E_FAIL` (the existing count check); a DXIL (shader model 6)
   container and a container with a zero checksum go through
   `vkd3d_shader_parse_dxbc` like every other part. None was measured;
   AutoCAD's own L4 covers its real shaders. `D3DStripShader` with
   `D3DCOMPILER_STRIP_ROOT_SIGNATURE` is unchanged (not needed by AutoCAD,
   not measured). Worth one line under "Open points".
3. **AutoCAD repository branch.** The AutoCAD notes were pushed to
   `topic/d3dcompiler-blob-part-root-signature` there; that repository's
   `AGENTS.md` allows pushes to `main` only. Merge them into `main` (or
   the maintainer records an exception). The text itself is accurate.
4. **Cosmetic.** Two lines of the L1 script have runs of spaces where a
   line continuation was joined (`curl ... -o "$tarball"         "https..."`,
   `-DDECLSPEC_EXPORT=         -I`). Harmless.

## For L4

The maintainer's run should use the patched winum build with **no**
copied `d3dcompiler_47.dll` in `system32` (round 2f/2g copied one in the
`acad-gfx` copy; use a fresh copy of `acad-release-fresh`), pinned
vkd3d-proton 3.0.1-winum-1, `concrt140=native,builtin`, GRAPHICSCONFIG
DirectX 12. Pass: `+loaddll` shows `system32\D3DCOMPILER_47.dll: builtin`,
0 × `D3D_BLOB_ROOT_SIGNATURE` FIXME, no assert or device lost, and orbit,
ViewCube, F12, LINE, save/reopen work.
