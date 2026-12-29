@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about a minute. Don't touch the mouse, nothing may cover the blue window.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (layered-size64 layered-size32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
