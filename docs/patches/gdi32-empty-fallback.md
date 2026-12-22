# Repeated empty fallback lookups in ScriptStringAnalyse

Trial only. AutoCAD DIM with dynamic prompts slowed after hovering a line.
On 2479491 all 360 sets of the 557-unit group exceeded 16 ms, median
43.571 ms. A 557-unit analysis had 500 consecutive identical controls,
501 items, 500 fallback attempts and zero selected fonts. The session
spent 14.486 of 17.472 measured seconds in the fallback branch including
LOGFONT and registry work. This does not isolate registry time alone.

Wine 11.23 resolves a name per item in dlls/gdi32/uniscribe/usp10.c.
Remember only the last script that yielded an empty name within a call.
Keep coverage checks, nonempty overrides, font creation and layout intact.
An override changed during analysis may be seen only on the next call.

Run python3 -B docs/wine-repro/user32-edit-wrap/compare.py with CLIP_WORK
set. Compare paired clean and fallback rows on each architecture. Check
the blank drawing with DYNMODE 3, DYNPROMPT 1, DIM and DIMLINEAR.
Release validation and cross-review pending.
No absolute time threshold is a Windows API contract.

## Trial results on 2026-12-22

| Level | Evidence |
|---|---|
| L0 | 9b6b87c built in run 51082554554. |
| L3 | [v6 control comparison](../wine-repro/user32-edit-wrap/README.md#wine-comparison-on-2026-12-22) matched all 12 sets of layout metrics against 185bd83. No timed set reached 16 ms after the change. |
| L4 | The maintainer reported smooth DIM in AutoCAD 2027 on Wayland with the fallback build. The launcher exited successfully and registry settings were restored. |

The timing comparison covers synthetic controls. The application result
is qualitative. [Windows 10 and 11 measurements](../wine-repro/user32-edit-wrap/README.md#windows-10-and-11-comparison-on-2026-12-22)
agree across both architectures. Five of six cases have different first
line lengths on Wine, including two with different line counts. Both
Wine builds give the same layout metrics. Nonempty registry override
coverage, Wine regression tests and independent review remain open.
