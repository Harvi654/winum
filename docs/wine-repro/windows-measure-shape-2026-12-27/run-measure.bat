@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes less than a minute. Do not touch the mouse.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
echo Running shape64.exe
echo ### shape64.exe >> %OUT%
shape64.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running shape32.exe
echo ### shape32.exe >> %OUT%
shape32.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Done. The result is in result.txt
pause
