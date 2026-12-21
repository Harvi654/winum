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
