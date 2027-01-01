@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. About two minutes. The last part changes the resolution of the screen for 15 seconds, twice.
cd /d "%~dp0"
set OUT=result-toolbar-modes.txt
ver > %OUT%
for %%a in (x86_64 i686) do (
  call :run wrap-width-%%a 5
  call :run wrap-width-%%a 6
)
for %%a in (x86_64 i686) do call :run mode-flush-%%a 15
echo END >> %OUT%
echo The result is in result-toolbar-modes.txt
pause
exit /b
:run
echo Running %1.exe %2
echo ### %1.exe %2 >> %OUT%
if not exist %1.exe echo MISSING >> %OUT%
%1.exe %2 >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
exit /b
