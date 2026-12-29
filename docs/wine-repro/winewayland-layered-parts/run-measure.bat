@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about seven minutes. Don't touch the mouse, nothing may cover the blue window.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
for %%p in (layered-parts64 layered-parts32 first-show64 first-show32) do (
  echo Running %%p.exe
  echo ### %%p.exe >> %OUT%
  %%p.exe >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
for %%p in (last-move64 last-move32) do for %%m in (move wheel) do (
  echo Running %%p.exe %%m
  echo ### %%p.exe %%m >> %OUT%
  %%p.exe 1000 %%m >> %OUT% 2>&1
  call echo exit %%ERRORLEVEL%% >> %OUT%
)
echo Done. The result is in result.txt
pause
