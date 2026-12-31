@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Each program ends by itself, after a minute at the latest.
rem Don't touch the mouse or the keyboard until it says Done.
cd /d "%~dp0"
set OUT=result-small.txt
ver > %OUT%
for %%b in (64 32) do (
  call :run filter-queue%%b.exe
  call :run ulw-failed%%b.exe windows
  call :run cursor-destroyed%%b.exe
)
echo END >> %OUT%
echo Done. The result is in %OUT%
pause
goto :eof

:run
echo %time% %*
echo ### %time% %* >> %OUT%
%* >> %OUT% 2>&1
echo exit %errorlevel% >> %OUT%
goto :eof
