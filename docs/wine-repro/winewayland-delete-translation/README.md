# Dedicated Delete translation

Run `bash "$POPUP_BASE" metrics delete-key` in the Wayland session. Copy
the verified bundle (50795383705, 307ee07) into separate clean Windows
10 and 11 directories and run run-measure.bat in each. Leave all keys
released until both programs exit. Match keyboard layouts where possible.
Check lang, foreground and modifiers before comparing results.

The probe compares MAPVK_VK_TO_CHAR and ToUnicodeEx with fixed keyboard
state. For unmodified cases it also uses TranslateMessage on a synthetic
message with the thread's actual state. The extended bit distinguishes
the two Delete messages. Both direct ToUnicodeEx calls use scan 0x53.
Check whether U+007F appears only on Wayland. Keep Insert, Backspace,
Ctrl+Backspace and the layout-dependent decimal character as controls.

On metrics the application trace showed VK_DELETE with scan 0x53 and
the extended bit. Focus often changed between down and up. No accelerator
lookup was observed. Run `python3 -B "$POPUP_DIR/delete-summary.py" LOG_DIR`
on the existing check trace. Queue records may repeat. The procedure
counts include sent and dispatched messages. The character counters
require U+007F and extended scan 0x53. A zero translation count does
not exclude direct ToUnicodeEx calls or an application message filter.
A probe difference alone cannot establish why an application ignores Delete.
Share only counts and probe results.

## Candidate retest

Use `bash "$POPUP_BASE" delkey delete-key` for the combined package from
run 50797231003 (75d330e). The script requires both architectures to
match all seven phases with no held modifiers and a foreground window.
Both measured decimal separators are accepted. Check the language in
the output if a control differs.

On the same 1920x1040 work area, run
`FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" delkey check`.
Use only a blank drawing and test keys. After the watch, finish a line,
press Esc twice, select the line and tap dedicated Delete once. Check
whether the selection disappears or command input gains a caret. Close
without saving and share the summaries only. An unmarked trace can now
be inspected with `python3 -B "$POPUP_DIR/frame-events.py" --detail LOG_DIR`.
It uses the largest tracked top-level window for the process when no
left Shift checkpoint is available.
