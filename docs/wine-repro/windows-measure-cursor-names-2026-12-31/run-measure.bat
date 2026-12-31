@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Ends by itself after a few seconds.
cd /d "%~dp0"
set OUT=result-names.txt
ver > %OUT%
for %%b in (64 32) do (
  echo ### cursor-names%%b >> %OUT%
  cursor-names%%b.exe >> %OUT% 2>&1
)
echo END OF ALL >> %OUT%
echo Done. The result is in %OUT%
pause
