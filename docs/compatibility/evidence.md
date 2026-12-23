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

## Prove that the check can fail

Before counting automated evidence, run a known-bad control through the
same decision path. For example, obscure a required image region, then
force capture failure with a valid previous image present. Record the
expected and actual verdict for both. See the [stack test](../../scripts/test-wayland-zorder.sh)
for separate accounting of failures and incomplete steps.

- **PASS** requires the intended target and transitions, a valid control
  and all required observations. Record the test revision and executable
  or script SHA-256, run ID and per-step capture identity. Use fresh paths,
  successful capture and a producer marker where a new frame is required.
- **FAIL** means a validated observation contradicts the expected behavior.
  A verified app missing its stated deadline can be a failure.
- **INCOMPLETE** means the check cannot decide, including a failed observer,
  unverified target, stale capture or failed control. Preserve any confirmed
  failures alongside incomplete steps. Neither outcome qualifies as a pass.

## Intermittent failures

Choose repetitions and a timeout before testing. Alternate matched variants,
record the order and separate incomplete attempts. Report failures / valid
attempts per setup. For zero failures in n independent trials at a constant
rate, the exact one-sided 95% upper bound is 1 − 0.05^(1/n), about 22%
for 12 trials. Runs sharing a warm process or prefix can be correlated.
Do not infer a fix from a clean streak. Report paired outcomes for paired
runs and retain the failing sequence for replay.

## Copy into the relevant probe or patch record

```md
### Question and date
User-visible failure and smallest operation:
Documented contract and URL:
Observed Windows behavior, OS build, architecture and probe revision:
Hypothesis and observation that would disprove it:
Test revision, SHA-256, run ID, fresh capture or frame evidence:
Known-bad control and expected/actual verdict, observer failure check:
Planned repeats, order, deadline, valid and incomplete counts:
Verdict per step (PASS / FAIL / INCOMPLETE) and reason:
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

## Choosing a sample size for a rare failure

Set a maximum tolerable rate p and a confidence level before the experiment.
For a one-sided 95% zero-failure demonstration, plan at least
ceil(log(0.05) / log(1 − p)) independent valid runs. For example, 59
clean runs support an upper bound below 5%, and 299 below 1%. These are
examples for a specific reliability claim. A confirmed failure defeats
this zero-failure criterion. Too few valid runs or unverified independence
leave the claim open. Record interruptions separately, investigate hangs
and never discard a failure by restarting the count.
