@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about one minute. Do not touch the mouse.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (frame5.2-64 frame6.0-64 frame6.1-64 frame6.2-64 frame10.0-64 frame5.2-32 frame6.0-32 frame6.1-32 frame6.2-32 frame10.0-32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
