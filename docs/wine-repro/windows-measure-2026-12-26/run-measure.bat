@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Takes about three minutes. Do not touch the mouse.
cd /d "%~dp0"
set OUT=result.txt
ver > %OUT%
echo Running resize64.exe
echo ### resize64.exe >> %OUT%
resize64.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running resize64.exe local
echo ### resize64.exe local >> %OUT%
resize64.exe local >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running resize32.exe
echo ### resize32.exe >> %OUT%
resize32.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running resize32.exe local
echo ### resize32.exe local >> %OUT%
resize32.exe local >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running resize64.exe formats
echo ### resize64.exe formats >> %OUT%
resize64.exe formats >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running resize64.exe local formats
echo ### resize64.exe local formats >> %OUT%
resize64.exe local formats >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe hidden
echo ### owners.exe hidden >> %OUT%
owners.exe hidden >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe later
echo ### owners.exe later >> %OUT%
owners.exe later >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe disabled
echo ### owners.exe disabled >> %OUT%
owners.exe disabled >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe minimized
echo ### owners.exe minimized >> %OUT%
owners.exe minimized >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe activate
echo ### owners.exe activate >> %OUT%
owners.exe activate >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe moved
echo ### owners.exe moved >> %OUT%
owners.exe moved >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Running owners.exe newowner
echo ### owners.exe newowner >> %OUT%
owners.exe newowner >> %OUT% 2>nul
echo exit %ERRORLEVEL% >> %OUT%
echo Running dirty.exe
echo ### dirty.exe >> %OUT%
dirty.exe >> %OUT% 2>&1
echo exit %ERRORLEVEL% >> %OUT%
echo Done. The result is in result.txt
pause
