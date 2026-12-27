@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about four minutes. Do not touch the mouse.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (hit64 hit32 child64 child32 dialog64 dialog32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
