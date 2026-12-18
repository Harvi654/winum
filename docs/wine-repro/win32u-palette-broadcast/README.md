# Palette notifications during activation

Measurement only, based on the 11.23-2 collection at 144ea4e.
The AutoCAD trace on the clipping topic (8987124) showed serial two-second
WM_PALETTEISCHANGING timeouts on four handles. Wine 11.23 set_active_window
in dlls/win32u/input.c queries the new window and can broadcast when it
returns nonzero. Determine what Windows does before choosing a fix.

Use the measure-bundle from [run 50319236221](https://github.com/Harvi654/winum/actions/runs/50319236221)
at bdd51d6. Verify SHA256SUMS, transfer a fresh copy into the offline
Windows 10 VM and run run-measure.bat on an interactive desktop. Do not
interact until both programs finish. Keep both result files and exitcodes.txt.
The display depth and RC_PALETTE flag characterize the desktop.

Each program opens three ordinary top-level windows. The direct control
sends a targeted notification to the base window and the second thread's
observer. Each phase activates the base then the target. For the target,
answer -1 delegates WM_QUERYNEWPALETTE to DefWindowProc. Values 0 and 1
select explicit replies. Query counts show whether that choice was used.
Self, local and peer count WM_PALETTEISCHANGING with the target as wParam.
Sent counts peer deliveries carrying ISMEX_SEND. The program measures
SetActiveWindow duration separately from the 300 ms observation period.

Check active, from_base and foreground before interpreting a missing
notification. Exit zero checks the direct control and active transitions.
The program asserts no expected palette outcome. It does not identify
AutoCAD recipients or simulate hung windows. An upstream-style regression
test requires observed Windows behavior and a paired Wine comparison.

## Windows 10 offline result

Both architectures exited 0 on a 32 bpp display with RC_PALETTE clear.
Each direct control recorded local=1 peer=1 sent=1. In all five phases
per architecture from_base=active=foreground=1, with query, self, local,
peer and sent all zero. All elapsed values were 0 ms at tick resolution.
No query reached the procedure, so the requested TRUE answer was never
used. No behavior on an actual palette device was measured.

## Windows 10 L1 result

The maintainer ran the standalone assertions from the palette-l1 artifact
of [50321031532](https://github.com/Harvi654/winum/actions/runs/50321031532)
at 264edca in the offline VM. Both x86_64 and i686 reported
`activation queries=0 changes=0`, `failures=0` and exit 0. The wrapper
counts skips as failures. The base and target activation checks and the
direct notification control passed. This validates the regression test
on Windows. Wine and AutoCAD require separate runs.
