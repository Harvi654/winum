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
Windows 10/11 edit-control, release validation and cross-review pending.
No absolute time threshold is a Windows API contract.
