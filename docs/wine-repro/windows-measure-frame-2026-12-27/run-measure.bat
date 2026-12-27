@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about half a minute. Do not touch the mouse.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (frame5-64 frame6-64 frame5-32 frame6-32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
