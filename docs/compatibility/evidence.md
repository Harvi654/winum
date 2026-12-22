# Evidence and experiment template

[Guide](README.md) · [Validation levels and clean room](../../AGENTS.md) · [Testing](../testing.md)

## What is known?

| Label | What to write |
| --- | --- |
| Documented | Link the public contract and explain the relevant distinction in your own words. |
| Observed | Name the probe, exact environment, action, result and repetitions. |
| Inferred | Explain the proposed cause and one observation that would disprove it. |
| Open | Identify missing conditions or contradictory results and the next discriminating check. |

Microsoft Learn guides probe design. Derive expected test values from
measurements on Windows. If they disagree, preserve both, check the
preconditions and repeat before generalizing. Reimplement observable
behavior independently. Keep vendor code, private symbols, disassembly,
raw traces, private drawings and identifying information out of this work.

## Compare one change at a time

1. Measure the Windows operation where it exists. Follow the offline L1
   procedure for Windows 10 on both architectures. Add a Windows 11
   comparison where version differences matter. Keep different results
   separate. A Windows observation cannot validate a Wayland protocol call.
2. Run the same case on vanilla Wine and the released Winum baseline.
   Record failures already present in each. For interacting candidates
   compare the same base with A alone, B alone and both where valid.
3. Remove the proposed fix in a matched build and replay. If an existing
   trial switch does this safely, record its scope. If B requires A, compare
   A against A+B and document why B alone was skipped. No production
   switch is required.
4. Exercise a nearby case that already works. Match renderer, driver,
   prefix snapshot and desktop. Repeat timing-sensitive cases in reverse
   order and report incomplete runs. Confirm the result without heavy tracing.
5. Follow the repository's L0–L5 and independent review rules. Driver-only
   exceptions need a reason and a reproducer. Preserve dissenting results
   and distinguish known deviations from untested combinations.

## Copy into the relevant probe or patch record

```md
### Question and date
User-visible failure and smallest operation:
Documented contract and URL:
Observed Windows behavior, OS build, architecture and probe revision:
Hypothesis and observation that would disprove it:
Build IDs, ordered patches, test command and setup:
App version, graphics path, GPU/driver, compositor, DPI and work area:
Window tree, owner, process boundary and action sequence:

| Build / variant | Repeats | Expected | Observed | Evidence link |
| --- | --- | --- | --- | --- |
| Vanilla | | | | |
| Released baseline | | | | |
| Candidate | | | | |
| Matched removal | | | | |
| Unaffected control | | | | |

Remaining risks, untested paths, interruptions and next check:
Validation level with date, reviewer and decision:
```

Record only sanitized summaries. Link a versioned test or CI run so a
reviewer can reproduce the observation without access to the original chat.
