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

## Foreground comparison and shutdown recipient

On the same work area use
`FRAME_WORK_RECT=0,0,1920,1040 bash "$POPUP_TEST" delkey owners`.
Prepare a single blank drawing and finish a line before pressing Enter.
During the 25 second observation, return to the drawing, select the
line, tap dedicated Delete once, pause three seconds and press Escape.
Leave the drawing open until the watch finishes. Close without saving.
The launcher still records keyboard diagnostics. No private input.
Share only the terminal summary.

For the native reference use one running AutoCAD instance and the same
drawing steps. From the extracted bundle directory in cmd.exe run
`focus-owner-x86_64.exe > focus-win.txt` and return to the drawing.
This comparison only needs one run on the Windows installation with
AutoCAD. Record whether the line disappeared and whether the command
input gained focus. No special arguments are required.

The observer polls foreground focus every 25 ms. Transient changes can
be missed. It never reads titles or keys. In Wine watch mode only,
it samples children on other threads every two seconds and records
window handles and fixed process/class categories in owners.local.
The summarizer joins those observations with the eventual WM_DESTROY
target. Handles can be reused and an absent or conflicting observation
does not identify the receiver. Neither a match nor a long interval
alone identifies which operation in the target caused the delay.

### Application comparison on the same delkey stack

The phase control (5e920dd) accepted Delete, translated VK_PROCESSKEY,
called ImeToAsciiEx and reposted the key. Focus moved to WPF. With
the additional diagnostic imm32 patch (b349110) both observed presses
passed directly as hardware messages, with unchanged window, message,
virtual key and lParam. Focus stayed in the drawing during observation.
The tester confirmed that the selected line was erased.

Run `bash "$POPUP_BASE" ime delete-key` to recheck the seven translation
controls on both architectures. This synthetic probe cannot exercise
physical IME routing. The application result covers a single setup.
Keep the experiment outside the release series pending checks for
active composition, real IME layouts, editing text, and X11.

The b349110 trial (50823553988) passed all seven translation controls
on both x86_64 and i686 with lang 0409, foreground 1 and modifiers 0.
Both reported exit 0, delete_controls_match=1 and protocol_matches=0.
The separate AutoCAD observation above covers physical Delete.
