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
echo Running resize64.exe edges
echo ### resize64.exe edges >> %OUT%
resize64.exe edges >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running resize64.exe local edges
echo ### resize64.exe local edges >> %OUT%
resize64.exe local edges >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running resize32.exe edges
echo ### resize32.exe edges >> %OUT%
resize32.exe edges >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe chain
echo ### owners.exe chain >> %OUT%
owners.exe chain >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe hidden
echo ### owners.exe hidden >> %OUT%
owners.exe hidden >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Done. The result is in result.txt
pause
