@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Ends by itself after about a minute. Leave the mouse alone meanwhile.
cd /d "%~dp0"
set OUT=result-capture.txt
ver > %OUT%
for %%b in (64 32) do (
  echo ### capture-lost%%b >> %OUT%
  capture-lost%%b.exe >> %OUT% 2>&1
)
echo END OF ALL >> %OUT%
echo Done. The result is in %OUT%
pause
