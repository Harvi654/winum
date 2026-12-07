# DBCT record: d3dcompiler root signature blob part

Pilot of [Deep Behavioral Conformance Testing](../../dbct.md) on the
candidate `patches/candidates/d3dcompiler-blob-part-root-signature/`
(patch SHA-256 `b822657b103e81df23f69e33cb254138ca0e2ced012a551d4c504b34001a18fe`,
revision v1). Started 2026-12-07 by Claude, continuing Codex's
interrupted round (Codex committed nothing in it). The patch itself is
unchanged by this round.

## Checkpoint

<!-- Update this block at every stop. -->

- **State (2026-12-07):** round 2 MEASURE program written
  (`measure-ext.c`, `dxil-fixtures.h`, `make-dxil-fixtures.sh`), builds
  with `-Wall -Wextra -Werror` for x86-64 and i686. DXIL fixtures and
  the local Wine runs (with and without the candidate) are in progress;
  `dxil-fixtures.h` is still a placeholder. **Windows 10 measurements:
  not run yet.**
- **Next step:** the maintainer runs both executables in the offline
  Windows 10 VM (commands in [README.md](README.md#round-2-dbct)) and
  returns the filtered lines. Then: fill the Windows column of the
  case table, classify every difference, decide which cases become
  Wine test assertions, and whether the implementation needs a change.
- **Not to repeat:** round 1 (`measure.c`) and L1 on Windows 10
  19045.6466; L0/L2 run 47739276007; the maintainer's AutoCAD L4.
- **Review status:** `measure-ext.c`, `make-dxil-fixtures.sh` and any
  later patch revision are Claude's code and need an independent review
  before the patch is promoted. Claude's cross review of 2026-12-07
  covers revision `63a68a8` only.

## Evidence already in place

| Item | Class | Source |
| --- | --- | --- |
| Shader with one RTS0 (fxc, `ps_5_1`, root signature 1.1) → `S_OK`, 92-byte one-section DXBC | VERIFIED | Windows 10 19045.6466, x86-64 and i686, round 1 |
| Standalone root signature (`rootsig_1_0`) → `S_OK`, the same 88 bytes | VERIFIED | round 1 |
| Shader without RTS0 → `E_FAIL`, null blob | VERIFIED | round 1 |
| Flags 1 on all three → `D3DERR_INVALIDCALL`, null blob | VERIFIED | round 1 |
| Output signature control unchanged on both shaders | VERIFIED | round 1 |
| The 24-check Wine test passes on Windows 10, both architectures | VERIFIED | L1 |
| Baseline Wine fails those 4 checks; the candidate passes; no other d3dcompiler_43/_47 unit changes | VERIFIED (Wine) | run 47739276007 |
| AutoCAD 2027.1.1 works with the patched builtin | VERIFIED (maintainer's report) | L4 |
| d3dcompiler_43 is not on the reference VM (error 126) | VERIFIED | round 1 |

Round 1 initialised the output pointer to NULL, so it did not show
whether Windows writes NULL or leaves the pointer alone on failure.

## Impact analysis

Source: Wine 11.23 `dlls/d3dcompiler_43/blob.c` with the full winum
series (no series patch touches d3dcompiler), and the bundled
`libs/vkd3d/libs/vkd3d-shader/dxbc.c`.

### APIs

- **Directly changed:** `D3DGetBlobPart(..., D3D_BLOB_ROOT_SIGNATURE, ...)`
  in d3dcompiler_47 only.
- **Shared code, not changed in behaviour:** `d3dcompiler_get_blob_part`
  also serves `D3DGetInputSignatureBlob`, `D3DGetOutputSignatureBlob`,
  `D3DGetInputAndOutputSignatureBlob` and `D3DGetDebugInfo`, which pass
  fixed other parts; `check_blob_part` is called only from there. The
  new `case` labels match part 11 only (INFERRED from the source; the
  L2 run shows no change in Wine's existing tests).
- **Related, unchanged:** `D3DStripShader` (`d3dcompiler_strip_shader`,
  `check_blob_strip`) ignores `D3DCOMPILER_STRIP_ROOT_SIGNATURE` (0x10)
  and keeps RTS0. Not touched by the patch; measured in this round
  because it is the inverse operation.
- **Builds:** d3dcompiler_43 and _46 compile the same file without the
  new code (`D3D_COMPILER_VERSION >= 47`), so they keep vanilla
  behaviour (part 11 there: `FIXME`, `E_FAIL`). `TAG_RTS0` is a new
  unconditional define with no behaviour of its own.

### Order of checks in `d3dcompiler_get_blob_part` (unchanged)

1. `!data || data_size < 32 || flags || !blob` → `D3DERR_INVALIDCALL`,
   `*blob` untouched.
2. Part above `D3D_BLOB_TEST_COMPILE_REPORT`, or between
   `D3D_BLOB_DEBUG_NAME` and `D3D_BLOB_TEST_ALTERNATE_SHADER` →
   `D3DERR_INVALIDCALL`.
3. `vkd3d_shader_parse_dxbc(flags 0)` fails → `E_FAIL`. It fails on a
   wrong magic, a checksum that differs from the one computed over
   **all `data_size` bytes** (an all-zero checksum included), version
   ≠ 1, a section offset or size outside `data_size`. It does **not**
   check the header's total size, alignment, or that the offset table
   fits in `data_size` (see "Pre-existing" below).
4. Sections whose tag fits the part are collected (**B1**).
5. Count rule per part (**B2**): for part 11, exactly one section,
   otherwise none.
6. None → `E_FAIL`. One section of part 11 → serialized as a new
   one-section DXBC with a freshly computed checksum (**B3**, existing
   serializer); the raw-payload branch is only for debug info, legacy
   and XNA parts.
7. `D3DCreateBlob` copies the bytes; the blob has refcount 1.

### Changed branches

| Id | Where | Before (vanilla) | After (candidate) |
| --- | --- | --- | --- |
| B1a | `check_blob_part`, part 11, tag RTS0 | `default`: FIXME, skip | add |
| B1b | `check_blob_part`, part 11, other tag | `default`: FIXME, skip | skip |
| B2a | count switch, part 11, count = 1 | `default`: FIXME (count is 0) | keep 1 |
| B2b | count switch, part 11, count ≠ 1 | `default`: FIXME | set 0 → `E_FAIL` |
| B3 | serialize path for part 11 | unreachable | one-section DXBC |

### Input equivalence classes for part 11 (Wine with the candidate)

| Class | Example | Wine result (INFERRED from source, then run) |
| --- | --- | --- |
| E1 invalid arguments | NULL data or out, size < 32, flags ≠ 0 | `D3DERR_INVALIDCALL`, out untouched |
| E2 container rejected by the parser | bad magic, bad or zero checksum, version 2, offset or size outside the data | `E_FAIL`, out untouched |
| E3 parsed, no RTS0 | plain shader, zero sections | `E_FAIL` |
| E4 parsed, one RTS0 | any payload (empty, 3 bytes, garbage, 1.0, 1.1), any position, alongside any other sections | `S_OK`, new one-section DXBC holding that payload |
| E5 parsed, two or more RTS0 entries | two payloads, the same payload twice, two entries pointing at one section | `E_FAIL` |
| E6 header fields the parser ignores | total size ≠ data size, unaligned offset, extra bytes after the container (these change the checksum → E2 unless it is recomputed over them) | as E3/E4 |

### Behaviour the patch changes on purpose, and what must stay

- Changes: E4 (`E_FAIL` → `S_OK` + DXBC) and the FIXME lines for part 11
  disappear. E5 was `E_FAIL` before and after.
- Must stay: every other part on every input (including inputs with
  RTS0), the argument checks and their order, `D3DStripShader`,
  d3dcompiler_43/_46.

### Coverage before this round

Wine's existing `tests/blob.c` covers, for other parts: NULL data,
NULL out, size 0, 28 and 32 bytes, flags 1, part `0xffffffff`, that the
out pointer is left alone on those failures, debug and reflection
stripping, strip flags `0xffffffff`. Our test adds part 11 on the three
round-1 inputs (with flags 0 and 1) and the output-signature control.

Missing, and relevant to the changed code: E5 (kills a mutant that
drops the B2 case, see below), RTS0 position and payload variety in
E4, E2 for part 11, whether Windows validates the RTS0 payload, out
pointer on failure for part 11, DXIL containers, and the strip flag.

### Pre-existing behaviour found on the way (not the patch)

- **Offset table not bounded (INFERRED):** `parse_dxbc` reads
  `chunk_count` offsets without checking that they fit in `data_size`.
  With a valid checksum and a large count it reads past the input. This
  affects every part and `D3DStripShader` in vanilla Wine as well. The
  `count_huge` / `count_max` cases run in their own processes with the
  input before an inaccessible page, so an over-read shows up as an
  access violation instead of silent garbage.
- **Truncated header:** Wine's existing test already marks the 32-byte
  header-only input `todo_wine` (Windows `D3DERR_INVALIDCALL`, Wine
  `E_FAIL`). The same split may appear in round 2's boundary cases.

## Technique applicability

| Technique | Applies? | How |
| --- | --- | --- |
| Boundary | Yes | sizes 32, 36, total−4, total−1, total+16; header total ±4 and 0; offsets at the end, last dword, unaligned, 0; section size ±4, huge; RTS0 payload 0, 3, 4 bytes |
| Negative | Yes | magic, version, checksum zero / flipped / stale after a payload change, NULL arguments, flags 2 and 0x80000000, part 13 |
| Combinatorial | Partly | pairwise where two checks compete: flags × NULL data, flags × short size, flags × bad checksum, invalid part × bad checksum, NULL out × found / not found / flags. A full product adds nothing: the checks are sequential |
| Differential | Yes, core | one executable on Windows 10, baseline Wine, candidate Wine |
| Stateful | Small | repeated extraction, extraction of the extracted blob, refcounts |
| Changed-line / branch | Yes, manual | the map below (no coverage tooling in the Wine build) |
| Mutation | Yes, manual | mutants below, each with the case that tells it apart |
| Bounded robustness | Yes | guard-page inputs, child process per case, 60 s limit; no open-ended fuzzing (the parser is vkd3d's, shared by all parts) |
| Resource / data integrity | Yes | blob is a copy (input overwritten afterwards), distinct blobs, refcount 1, exact bytes and checksum state of every output |

### Test-to-branch map

| Branch | Covered by (existing test) | Covered by (round 2 case) |
| --- | --- | --- |
| B1a | test cases 0, 2 | anchor, order, payload, versions, dxil |
| B1b | case 0 (other sections), case 1 | all inputs with other sections |
| B2a | cases 0, 2 | anchor, order, payload, versions |
| B2b (0 sections) | case 1 | absent, strip → root |
| B2b (≥ 2) | — | two_rts0, dup_rts0 |
| B3 | cases 0, 2 (exact bytes) | every `S_OK` row (bytes and checksum state) |
| Argument checks before B1 | cases 3–5 (flags 1) | precedence, null_out_* |
| Parser before B1 | — | checksum, bounds, count_* |

### Mutants of the candidate and what tells them apart

| Mutant | Existing test | Round 2 |
| --- | --- | --- |
| M1 drop the `check_blob_part` case | killed (= baseline, 4 failures) | — |
| M2 drop the count-switch case (no "exactly one" rule) | survives | two_rts0 / dup_rts0 give a two-section DXBC instead of `E_FAIL` (Wine run below) |
| M3 return the raw payload (add part 11 to the raw list) | killed (bytes) | — |
| M4 select another tag | killed | — |
| M5 also add RTS0 to `ALL_SIGNATURE` | survives | neighbours: `all_sig` on fxc_rts0 (ISGN, OSGN, RTS0 = 3) |
| M6 drop the version guard | not testable on Windows (no d3dcompiler_43 on the VM) | review only |

Whether M2's and M5's behaviour is *wrong* depends on Windows' answer
for those cases; that is what round 2 measures.

## Round 2 case catalogue

All inputs are embedded or assembled from embedded sections; the
assembled ones carry a checksum computed by the program unless the case
says otherwise. The `selfcheck` case proves the program's checksum and
layout reproduce the three fixtures Windows produced (rebuilt
byte-identical, checksum `valid`).

| Case | What it measures | Why |
| --- | --- | --- |
| selfcheck | fixture digests, checksum state, rebuild identical | harness validity |
| anchor | round 1's three inputs through guarded copies, out pointer starts as a sentinel | harness reproduces round 1; out pointer on failure |
| two_rts0 | plain shader + RTS0 1.1 + RTS0 1.0, both orders | E5, M2 |
| dup_rts0 | same RTS0 twice; two directory entries for one RTS0 | E5 |
| order | RTS0 first; all sections reversed | E4 position |
| payload | empty RTS0 (with shader, and alone), 4 bytes `ff`, 3 bytes, version 3 header | does Windows validate the payload? |
| versions | root signature 1.0 embedded in a shader; 1.1 standalone | 1.0 / 1.1 |
| absent | zero sections; plain shader rebuilt | E3 |
| checksum | zero and one-bit-flipped checksum on four inputs; stale after a payload change; output signature on a zero-checksum shader | E2, whether Windows checks the checksum at all |
| bounds | extra bytes, short sizes, header total, version, magic, offsets, section sizes, counts | E2/E6 |
| count_huge, count_max | section count 0x10000 / 0xffffffff with a valid checksum | pre-existing over-read; isolated |
| precedence | NULL data × flags, size 0/31 × flags, flags 2 and 0x80000000, bad checksum × flags, part 12 and 13 with and without other errors | error order |
| null_out_ok, null_out_missing, null_out_flags | NULL out pointer when RTS0 exists, does not exist, and with flags | isolated, may crash |
| neighbours | parts 0–10 and 12 on fxc_rts0, the standalone root signature and the two-RTS0 container | must stay; M5 |
| strip | `D3DStripShader` on fxc_rts0 with 0, 0x10, 0x1, 0x2, 0x8, 0x1f, 0xffffffff, then part 11 of each output | the strip flag; part 11 after stripping |
| strip_inputs | strip 0 / 0x10 on the standalone root signature, 0x10 on the plain and two-RTS0 inputs, on a zero-checksum input | idem |
| strip_null_out | strip with a NULL out pointer | isolated |
| dxil, dxil_parts, dxil_strip | DXC `ps_6_0` with and without `[RootSignature]`, DXC `rootsig_1_1`; each as produced, with a computed and with a zero checksum | DXIL / SM6 containers |
| lifetime | blob is a copy, second extraction distinct and equal, extract of extract, AddRef/Release counts | ownership |

## Results

### Wine (local builds)

To be filled from the local runs (see below).

### Windows 10

Not run yet.

## Remaining unknowns

To be updated after the Windows run.

## Limitations

- Wine results come from local builds of the GitHub mirror of the
  `wine-11.23` tag (the official tarball host was not reachable from the
  build environment) with `--disable-tests`; CI's L0/L2 use the
  SHA-256-verified tarball.
- DXIL fixtures come from DXC built from the pinned source tag (the
  release download host was not reachable); see
  `make-dxil-fixtures.sh`.
- Windows 11 is deferred; d3dcompiler_43 is not measured.
