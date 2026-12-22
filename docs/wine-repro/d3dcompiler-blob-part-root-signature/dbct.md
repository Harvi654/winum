# DBCT record: d3dcompiler root signature blob part

Pilot of [Deep Behavioral Conformance Testing](../../dbct.md) on the
candidate `patches/candidates/d3dcompiler-blob-part-root-signature/`
(patch SHA-256 `b822657b103e81df23f69e33cb254138ca0e2ced012a551d4c504b34001a18fe`,
revision v1). Started 2026-12-07 by Claude, continuing Codex's
interrupted round (Codex committed nothing in it). The baseline comparison below uses v1. The series now contains v2.

## Checkpoint

<!-- Update this block at every stop. -->

- **State (2026-12-07):** round 2 measured on Windows 10 19045.6466,
  both architectures, and compared with Wine baseline and v1. One
  defect in v1 (D1: several RTS0 sections) is fixed in patch v2 (test
  first: 6 failures on v1; v2: 36/36 locally on both architectures;
  two-RTS0 DBCT results now byte-identical to Windows; single-RTS0
  results unchanged from v1). Run 47784985905 passed L0/L2 for v2.
- **v2 L1 (2026-12-07):** passed on Windows 10 19045.6466, 36 checks
  on x86-64 and i686, zero failures, todos or skips.
- **v2 cross review (2026-12-07, Codex):** no blocking defect; two P2
  measurement gaps and one P3 wording point
  ([cross-review-v2-2026-12-07.md](cross-review-v2-2026-12-07.md)).
- **v2 L4 trial build:** Build Wine run 47797126467 on
  `test-run/d3dcompiler-blob-part-root-signature` (`f688b14`,
  winum-11.23-1 series + v2). The maintainer completed L4 on 2026-12-07.
  See the [setup and results](../../patches/d3dcompiler-blob-part-root-signature.md#validation).
  The release series included v2 on 2026-12-10.
- **Follow-up:** measure a directory-only swap and input integrity with
  a new Windows run and review of `measure-ext.c` revision 3. Separate later topics: D5 strip
  flag, D2-D4 container validation and the over-read.
- **Not to repeat:** round 1 (`measure.c`) and L1 on Windows 10
  19045.6466; L0/L2 run 47739276007; the maintainer's AutoCAD L4.
- **Review status:** patch v2, `measure-ext.c` (revision 2) and
  `make-dxil-fixtures.sh` were reviewed by Codex (2026-12-07). Claude's
  cross review of 2026-12-07 covers v1 (revision `63a68a8`). Any
  revision 3 of `measure-ext.c` needs its own review.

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

This analysis and the comparison tables below describe v1. The
checkpoint above records the v2 correction to B2 for multiple RTS0 entries.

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

- **Offset table not bounded (VERIFIED on Wine, baseline and
  candidate alike):** `parse_dxbc` reads `chunk_count` offsets without
  checking that they fit in `data_size`. It stops at the first entry
  that is out of range, so a large count alone (`count_huge`,
  `count_max`) only gives `E_FAIL`; but when every entry that fits is
  acceptable (`count_overrun`), it reads the next one past the input:
  access violation (`0xc0000005`) on both architectures, with the input
  before an inaccessible page. Every part and `D3DStripShader` in
  vanilla Wine share it; the patch neither causes nor changes it. It is
  a robustness defect in vkd3d-shader, a separate topic, and only
  matters if Windows rejects such input cleanly.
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
| M2 drop the count-switch case (no "exactly one" rule) | survives | killed on Wine: two_rts0, dup_rts0 and strip_inputs return a two-section DXBC (`S_OK`) instead of `E_FAIL` (5 lines differ) |
| M3 return the raw payload (add part 11 to the raw list) | killed (bytes) | — |
| M4 select another tag | killed | — |
| M5 also add RTS0 to `ALL_SIGNATURE` | survives | killed on Wine: neighbours `all_sig` on fxc_rts0 returns ISGN+OSGN+RTS0 (`S_OK`) instead of `E_FAIL` (1 line differs) |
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
| count_huge, count_max | section count 0x10000 / 0xffffffff with a valid checksum | large counts; isolated |
| count_fits, count_overrun | every directory entry points at a 1-byte section inside the header; count = entries (fits) or entries + 1 (the last entry lies past the input) | pre-existing over-read; isolated |
| precedence | NULL data × flags, size 0/31 × flags, flags 2 and 0x80000000, bad checksum × flags, part 12 and 13 with and without other errors | error order |
| null_out_ok, null_out_missing, null_out_flags | NULL out pointer when RTS0 exists, does not exist, and with flags | isolated, may crash |
| neighbours | parts 0–10 and 12 on fxc_rts0, the standalone root signature and the two-RTS0 container | must stay; M5 |
| strip | `D3DStripShader` on fxc_rts0 with 0, 0x10, 0x1, 0x2, 0x8, 0x1f, 0xffffffff, then part 11 of each output | the strip flag; part 11 after stripping |
| strip_inputs | strip 0 / 0x10 on the standalone root signature, 0x10 on the plain and two-RTS0 inputs, on a zero-checksum input | idem |
| strip_null_out | strip with a NULL out pointer | isolated |
| dxil, dxil_parts, dxil_strip | DXC `ps_6_0` with and without `[RootSignature]`, DXC `rootsig_1_1`; each as produced, with a computed and with a zero checksum | DXIL / SM6 containers |
| lifetime | blob is a copy, second extraction distinct and equal, extract of extract, AddRef/Release counts | ownership |

## Results

### Wine (local builds, 2026-12-07)

Wine 11.23 (GitHub mirror of the `wine-11.23` tag) with the full winum
series, `--disable-tests`, x86-64 and i386 (new WoW64), run with
`WINEDEBUG=-all`. Variants differ only in `dlls/d3dcompiler_43`:
baseline (series), candidate (series + patch), M2, M5. Outputs:
[results-wine-baseline.txt](results-wine-baseline.txt),
[results-wine-candidate.txt](results-wine-candidate.txt) (x86-64; the
i686 output is identical apart from `pointer_bits`, in every variant).

- `selfcheck`: the program's checksum and layout reproduce all three
  Windows fixtures byte for byte; all six fixtures have valid checksums
  (DXC signed its output).
- Baseline against candidate: 32 lines differ, all of them `part=root`
  calls (and the lifetime case built on one): baseline `E_FAIL`,
  candidate `S_OK`. Every other part, every strip call, every argument
  and precedence case, every parser rejection is identical. This is
  the Wine-side evidence for "must stay".
- Candidate, part 11 (all in line with the source analysis):
  - one RTS0 → `S_OK`, one-section DXBC with a fresh valid checksum,
    for every position, payload (empty → 44 bytes, 3 bytes → 47, garbage,
    version 3), version 1.0 or 1.1, fxc or DXIL container, header total
    size wrong or zero, section size 4 smaller than stored;
  - two RTS0 (distinct, identical, aliased) → `E_FAIL`;
  - any checksum mismatch (zero, flipped, stale, extra bytes beyond the
    container) → `E_FAIL`; with the checksum recomputed over the extra
    bytes → `S_OK`;
  - short sizes 32-87 → `E_FAIL`; size 0 and 31 → `D3DERR_INVALIDCALL`;
  - NULL data or out pointer, nonzero flags, part 13 →
    `D3DERR_INVALIDCALL` before any parsing; part 12 → `E_FAIL`;
  - out pointer left unchanged on every failure.
- Strip: Wine ignores `D3DCOMPILER_STRIP_ROOT_SIGNATURE`; RTS0 stays and
  part 11 of the stripped output still succeeds. Strip with a NULL out
  pointer → `E_FAIL`; on a zero-checksum input → `E_FAIL`.
- DXIL: part 11 works on DXC containers like on fxc ones; DXC's
  `rootsig_1_1` output is byte-identical to the part Windows extracted
  from the fxc shader in round 1. The signature parts (0-4) fail on
  DXIL in both baseline and candidate (Wine knows ISGN/OSGN, not
  ISG1/OSG1; pre-existing, outside this patch).
- Lifetime: a copy (input overwritten afterwards, blob unchanged),
  separate blobs per call, extract-of-extract identical, refcount
  1 → 2 → 1 → 0.
- `count_overrun`: access violation, see "Pre-existing" above.

### Windows 10 (2026-12-07)

Offline VM, Windows 10 build 19045.6466, system d3dcompiler_47, run
from a normal (non-administrator) Command Prompt. Outputs:
[results-windows10-x86_64.txt](results-windows10-x86_64.txt),
[results-windows10-i686.txt](results-windows10-i686.txt). Both
architectures are identical apart from `pointer_bits`; 26 cases, no
abnormal exit. `selfcheck` matches the Wine run (same fixture digests,
all checksums valid, rebuilt fixtures identical), so both sides got the
same bytes.

### Comparison: Windows against Wine with the candidate

Of 218 lines, these differ; everything else is identical. Where both
succeed, outputs of up to 256 bytes are compared byte for byte
(checksums included); larger outputs (DXIL) by size, FNV-1a and their
section list only.

| # | Cases | Windows (VERIFIED) | Candidate | Baseline | Class |
| --- | --- | --- | --- | --- | --- |
| D1 | two_rts0 (both orders), dup_rts0 (same payload twice) | `S_OK`: one-section DXBC with the **first** RTS0 (directory and physical order were swapped together, so which order decides is not measured) | `E_FAIL` | `E_FAIL` | **Defect in the patch**: the "exactly one section" rule (B2) is wrong for part 11 |
| D2 | dup_rts0 alias (two entries, one section) | `D3DERR_INVALIDCALL` | `E_FAIL` | `E_FAIL` | pre-existing container validation |
| D3 | bounds: size ≠ header total (extra bytes, 32-87 bytes), header total ±4 or 0, version 2, magic, offset at end / last dword / 0 / unaligned, section size +4 or huge, count 2; count_huge, count_max, count_fits, count_overrun | `D3DERR_INVALIDCALL`, cleanly | `E_FAIL`; header total ±4 / 0 → `S_OK`; count_overrun → access violation | same | pre-existing container validation (Wine's existing `todo_wine` for the 32-byte header is the same split); the over-read is a vkd3d-shader robustness defect |
| D4 | part 13 on a zero-checksum input | `E_FAIL` (container checked before the part range) | `D3DERR_INVALIDCALL` | same | pre-existing check order |
| D5 | strip with 0x10, 0x1f, 0xffffffff | RTS0 removed (root-only input → 32-byte DXBC with no sections); part 11 of the result → `E_FAIL` | RTS0 kept | same | gap in `D3DStripShader`, outside this patch |
| D6 | input/output/io signature of the DXIL container | `S_OK` with ISG1 / OSG1 | `E_FAIL` | same | pre-existing, outside this patch |

Matches (VERIFIED on Windows and Wine with the candidate): one RTS0 in
any position; payloads are **not validated** (empty, 3 bytes,
`ffffffff`, version 3 all returned as is, byte-identical); root
signature 1.0 and 1.1, embedded and standalone; fxc and DXIL
containers; zero, flipped and stale checksums → `E_FAIL`; checksum
recomputed over a larger container whose header total says so →
`S_OK`; section size 4 smaller than stored → `S_OK`, 84 bytes; count 0
→ `E_FAIL`; NULL data or out pointer, size 0 or 31, flags 1, 2 and
0x80000000 (also with a bad checksum or NULL data) →
`D3DERR_INVALIDCALL`; part 12 → `E_FAIL`, part 13 on valid input →
`D3DERR_INVALIDCALL`; **the out pointer is left unchanged on every
failure**; all other parts on fxc inputs with RTS0 (one or two)
unchanged (M5 behaviour is wrong: `all_sig` → `E_FAIL`); strip with 0,
0x1, 0x2, 0x8 keeps RTS0; strip with a NULL out pointer and with a
zero-checksum input → `E_FAIL`; ownership (copy, distinct blobs,
refcount 1).

### Decisions

- **D1, implemented in v2:** for part 11, use the first RTS0
  section when there are several, instead of failing. Test first: add
  two-RTS0 inputs to the Wine test (they fail on v1), then L1 on
  Windows again because the test changes, then the fix, then an
  independent cross review. M2's two-section output is wrong too, so
  the new assertions also kill M2.
- **D2-D4, D6** are pre-existing in vanilla Wine and affect every part;
  not folded into this patch. D3's `S_OK` for a wrong header total is
  the parser's, the same for e.g. the output signature. Candidate
  topic for later: container validation in d3dcompiler (Windows answers
  `D3DERR_INVALIDCALL`), including the bounded offset table that fixes
  the over-read.
- **D5** is a separate, small candidate (`D3DStripShader` with
  `D3DCOMPILER_STRIP_ROOT_SIGNATURE`), now with measured expectations.
  AutoCAD does not need it.

## Round 2 questions and remaining unknowns

Answered by the Windows run (see the comparison above); the table is
kept as the question list of round 2.

| Question | Wine (v1) | Why it matters |
| --- | --- | --- |
| Two or more RTS0 entries | `E_FAIL` | decides whether the B2 rule is right |
| Payload validation (empty, 3 bytes, garbage, version 3) | copied as is | if Windows rejects them, the patch returns data Windows would not |
| RTS0 position (first, reversed order) | found | — |
| Checksum checked at all? zero checksum accepted? | rejected | callers with unsigned containers |
| Extra bytes after the container, header total size ignored? | checksum over all bytes | callers passing buffer sizes |
| Short sizes (32-87), truncated sections | `E_FAIL` | Wine's existing `todo_wine` suggests Windows says `D3DERR_INVALIDCALL` |
| Out pointer on failure | unchanged | callers that do not initialise it |
| NULL out pointer | `D3DERR_INVALIDCALL` | crash vs error |
| Part 12, part 13 on these inputs | `E_FAIL`, `D3DERR_INVALIDCALL` | range check next to the new part |
| Strip flag 0x10 | ignored | the inverse operation; separate gap if Windows strips |
| DXIL containers | extracted | SM6 programs |
| Signature parts on DXIL | `E_FAIL` | pre-existing, out of scope; recorded only |
| `count_overrun` | access violation | pre-existing vkd3d robustness |
| Windows 11, d3dcompiler_43 | — | NOT_APPLICABLE in this round (deferred / not on the VM) |

Still UNKNOWN after round 2: whether Windows also takes the first of
several sections for other parts (only part 11 was measured with
duplicates); Windows 11; d3dcompiler_43. Raised by the v2 cross review
([cross-review-v2-2026-12-07.md](cross-review-v2-2026-12-07.md)):
whether "first" means first in the directory or first in the file (v2
takes directory order; `two_rts0` swapped both at once), and whether
either API modifies the caller's input buffer (not compared before and
after). Both are for `measure-ext.c` revision 3.

## Limitations

- Wine results come from local builds of the GitHub mirror of the
  `wine-11.23` tag (the official tarball host was not reachable from the
  build environment) with `--disable-tests`; CI's L0/L2 use the
  SHA-256-verified tarball.
- DXIL fixtures come from DXC built from the pinned source tag (the
  release download host was not reachable); see
  `make-dxil-fixtures.sh`.
- Windows 11 is deferred; d3dcompiler_43 is not measured.
