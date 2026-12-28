@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about two minutes. Do not touch the mouse.
rem The numbers are set for this session only and set back. If a file says NOT SET BACK, restore the snapshot.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (metrics5.2-64 metrics6.0-64 metrics5.2-32 metrics6.0-32 dialog-owner64 dialog-owner32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
