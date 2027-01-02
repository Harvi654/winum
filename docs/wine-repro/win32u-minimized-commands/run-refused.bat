@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. One minute. Shows windows, doesn't click and doesn't touch the resolution of the screen.
cd /d "%~dp0"
set OUT=result-refused.txt
ver > %OUT%
echo Please don't touch the mouse and the keyboard for a minute.
for %%a in (x86_64 i686) do call :run minimized-refused-%%a
echo END >> %OUT%
echo The result is in result-refused.txt
pause
exit /b
:run
echo Running %1.exe
echo ### %1.exe >> %OUT%
if not exist %1.exe echo MISSING >> %OUT%
%1.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
exit /b
