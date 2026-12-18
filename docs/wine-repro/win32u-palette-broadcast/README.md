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
