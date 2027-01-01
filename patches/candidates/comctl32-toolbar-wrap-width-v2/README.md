# A toolbar begins a new row too early, version 2

Status: **candidate**, its test has to run on Windows again. In the [consolidated series](../consolidated/README.md) in place of [version 1](../comctl32-toolbar-wrap-width/README.md), which has the whole description and stays as it is in step30. Not in patches/series.

**The change of the toolbar is the same.** Only the test is stricter, R167 of the [review of step30](../../../docs/compatibility/review-step30.md): it looks at the result of each TB_ADDBUTTONSA, at TB_BUTTONCOUNT and at each TB_GETITEMRECT, and ends the case if a step fails. Before, a rectangle that wasn't filled in could have been compared.

## Validation

| Level | |
| --- | --- |
| L0 | applies in the consolidated series with --fuzz=0. The full build, both architectures: step31, run 53175614511 |
| L1 | **not yet with this test,** [windows-l1-toolbar-2027-01-02](../../../docs/wine-repro/windows-l1-toolbar-2027-01-02/README.md). Version 1 passed on Windows 10 and 11 |
| L2 | KWin: toolbar 16919 tests, 0 failures, x86_64 and i686 |
| L3, L4 | version 1, the code is the same |

<!-- winum-test: l1 -->
