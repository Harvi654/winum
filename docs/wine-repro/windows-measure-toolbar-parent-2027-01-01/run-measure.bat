@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Less than a minute. Shows nothing and doesn't touch the resolution of the screen.
cd /d "%~dp0"
set OUT=result-toolbar-parent.txt
ver > %OUT%
for %%a in (x86_64 i686) do (
  call :run wrap-parent-%%a 5
  call :run wrap-parent-%%a 6
)
echo END >> %OUT%
echo The result is in result-toolbar-parent.txt
pause
exit /b
:run
echo Running %1.exe %2
echo ### %1.exe %2 >> %OUT%
if not exist %1.exe echo MISSING >> %OUT%
%1.exe %2 >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
exit /b
