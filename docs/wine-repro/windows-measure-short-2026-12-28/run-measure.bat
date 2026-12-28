@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes a few minutes at most. The screen may flicker.
rem The numbers are set for this session only and set back. Restore the snapshot afterwards.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (short6.0-64 short5.2-64 short6.0-32 short5.2-32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
