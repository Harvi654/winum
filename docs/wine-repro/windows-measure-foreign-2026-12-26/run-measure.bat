@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about two minutes. Do not touch the mouse.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
echo Running foreign64.exe
echo ### foreign64.exe >> %OUT%
foreign64.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running foreign64.exe own
echo ### foreign64.exe own >> %OUT%
foreign64.exe own >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running foreign32.exe
echo ### foreign32.exe >> %OUT%
foreign32.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running foreign32.exe own
echo ### foreign32.exe own >> %OUT%
foreign32.exe own >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running batch64.exe
echo ### batch64.exe >> %OUT%
batch64.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running batch32.exe
echo ### batch32.exe >> %OUT%
batch32.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Done. The result is in result.txt
pause
