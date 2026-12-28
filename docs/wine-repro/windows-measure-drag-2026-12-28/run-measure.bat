@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes less than one minute. Do not touch the mouse.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (drag-release64 drag-release32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe self >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
