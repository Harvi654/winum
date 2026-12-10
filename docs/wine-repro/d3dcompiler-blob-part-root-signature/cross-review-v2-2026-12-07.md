# Cross-review of v2: d3dcompiler root signature blob part

Date: 2026-12-07. Reviewer: Codex. Author of v2, of `measure-ext.c` and
of `make-dxil-fixtures.sh`: Claude. The review was given in the
conversation with the maintainer and is recorded here by Claude in the
reviewer's terms; Codex changed nothing in the repository.

**Verdict:** no blocking defect. v2 is ready for the maintainer's
decision on L4 and on promotion; the candidate stays outside
`patches/series` until then.

## Inputs

**Read in full:** commits `2cd32d0` (round 2 Windows results and the
comparison), `723a3b0` (patch v2, test first) and `f688b14` (the
`test-run` branch with v2 and the paired workflow);
`measure-ext.c`; `make-dxil-fixtures.sh`. **Verified:** the paired CI
run 47784985905 (L0/L2 of v2) and the v2 L1 results reported by the
maintainer (36 checks, x86-64 and i686, no failures).

## Findings

**P2 - directory order and physical order are not told apart.** In
`two_rts0` the second variant swaps both the directory entries and the
sections' physical order at the same time, so the measurement shows
that Windows returns the first RTS0 in *one* of the two orders, not
which. v2 takes the first in directory order (as Wine's container
parser lists them). A case with two different RTS0 sections at fixed
physical positions and only the directory entries swapped would settle
it. Until then, dbct.md says "first section" without claiming which
order.

**P2 - input integrity is not checked.** The MEASURE program does not
compare its input buffer before and after the call, so "the API does
not modify the caller's container" is not measured, for success or for
failure, for `D3DGetBlobPart` or `D3DStripShader`.

**P3 - "every returned byte" is too strong.** Outputs above 256 bytes
are printed as size, FNV-1a and the section list, not as hex. The
comparison claim is narrowed to: every returned byte for outputs up to
256 bytes; larger outputs by size, FNV-1a and sections.

**L4:** v1 and v2 differ only for inputs with several RTS0 sections. If
AutoCAD's shaders carry one RTS0 each, the maintainer's v1 L4 already
covers the code path v2 takes; repeating L4 is not needed for that
reason, but remains the maintainer's decision.

## Follow-up

- `measure-ext.c` revision 3: a directory-only swap case, and an input
  integrity check (copy before, compare after) for both APIs on success
  and on failure. Needs another Windows 10 run (both architectures)
  and a review of revision 3 by an assistant who did not write it.
- dbct.md: wording narrowed (P3) and the two questions added to the
  remaining unknowns (P2).
