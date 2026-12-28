@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about two minutes. It moves the mouse, so leave the mouse alone.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (cursor-clip64 cursor-clip32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
