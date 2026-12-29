@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. The part that is needed most, for a slow machine. About a minute on a fast one.
rem Don't touch the mouse or the keyboard, nothing may cover the blue window. It ends by itself.
cd /d "%~dp0"
set OUT=result-quick.txt
ver > %OUT%
for %%b in (64 32) do (
  echo Running layered-parts%%b.exe
  echo ### layered-parts%%b.exe >> %OUT%
  layered-parts%%b.exe windows 1 9 >> %OUT% 2>&1
  layered-parts%%b.exe windows 13 13 >> %OUT% 2>&1
  layered-parts%%b.exe windows 17 21 >> %OUT% 2>&1
  layered-parts%%b.exe windows 29 30 >> %OUT% 2>&1
  echo Running last-move%%b.exe
  echo ### last-move%%b.exe >> %OUT%
  last-move%%b.exe 200 move >> %OUT% 2>&1
  last-move%%b.exe 200 wheel >> %OUT% 2>&1
)
echo Done. The result is in result-quick.txt
pause
