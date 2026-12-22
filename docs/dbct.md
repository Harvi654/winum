# Deep Behavioral Conformance Testing (DBCT)

Pilot started 2026-12-07 on the candidate
`d3dcompiler-blob-part-root-signature`
([its DBCT record](wine-repro/d3dcompiler-blob-part-root-signature/dbct.md)).
DBCT supplements the validation levels L0-L5 in `AGENTS.md`; it does not
replace or lower any of them. A patch can reach L4 and still have
unknown edges. DBCT is how we look for those edges on purpose, measure
them on Windows, and write down what is still unknown.

The goal is evidence, not a large number of assertions. A DBCT round
ends with a list of what was measured, what was only inferred, and what
was not looked at. It never claims complete Windows compatibility.

## When

- For a patch whose L4 already passed, before it goes into
  `patches/series` (pilot), or later for a patch already in the series.
- Again when the implementation changes, or when a regression risk is
  found.

## Steps

1. **State check.** What is committed, what CI ran (run id, commit, patch
   SHA-256), which levels were reached and with which build. Nothing is
   measured again without a reason.
2. **Impact analysis**, from Wine's open source only:
   - public APIs reached directly and through shared functions;
   - the changed branches and conditions, before and after;
   - input equivalence classes and the result Wine gives for each;
   - behaviour the patch changes on purpose, and behaviour that must stay;
   - existing coverage (Wine's tests, our test), and missing boundary,
     negative and ordering cases;
   - ownership and lifetime of what the API returns;
   - pre-existing defects found on the way, kept apart from the patch.
3. **Technique choice.** For each of boundary, negative, combinatorial,
   differential, stateful, changed-line/branch coverage, mutation,
   bounded robustness and resource/data-integrity checks: does it apply,
   and what it would find. Without coverage tooling, a manual
   test-to-branch map; no invented coverage percentages.
4. **Extended MEASURE program.** Original synthetic inputs only, embedded
   in the program so Windows and Wine see the same bytes. Cases that may
   end abnormally run in their own child process. Inputs that could be
   over-read sit before an inaccessible page. Every call records its
   inputs, HRESULT, the output (or that it was left unchanged) and side
   effects. The same executable runs on Windows 10 (both architectures),
   on the Wine baseline, and on Wine with the patch.
5. **Comparison.** Windows against baseline Wine and patched Wine, per
   case. A difference is classified (below) before anything is changed.
   Regression assertions are added to the Wine test only for measured
   behaviour that is relevant to the patch. The implementation is changed
   only for a measured difference that matters, never for a hypothetical
   edge case.
6. **Record.** Completed work, evidence, coverage map, unknowns,
   limitations, the exact next step, as a checkpoint another session can
   resume from.

## Evidence classes

| Class | Meaning |
| --- | --- |
| VERIFIED | Supported by a measurement on the reference Windows (build named), or by a run of the named Wine build. |
| DOCUMENTED | Public documentation says so; not measured yet. |
| INFERRED | Follows from reading Wine's source or from other evidence; not run. |
| UNKNOWN | Not enough evidence either way. |
| NOT_APPLICABLE | Out of scope, with the reason. |

Pending, skipped, interrupted or unexecuted measurements are never
recorded as passed. A Wine result is only ever evidence about Wine.

## Differences, once measured

- **Defect in the patch:** the changed code behaves unlike Windows in a
  case it handles. Fixed as a new revision (`vN`), with the test first,
  and a new independent cross review.
- **Pre-existing deviation:** vanilla Wine already behaved that way and
  the patch does not change it. Recorded; a separate topic if it matters
  to a program, never folded into the patch.
- **Coverage gap:** behaviour is the same, but no test holds it. A test
  is added when the case is relevant to the patch.
- **Out of scope:** recorded with the reason.

## Rules that do not change

Clean room, Windows 10 offline VM only, original synthetic inputs,
expected values only from measurements, version gates kept, cross review
of any new code by an assistant who did not write it, no promotion to
`patches/series` and no tags or releases by an assistant.
