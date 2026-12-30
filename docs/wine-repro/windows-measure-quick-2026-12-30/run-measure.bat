@echo off
rem AI-assisted (Claude), LGPL-2.1-or-later. Each program ends by itself, after a minute at the latest.
rem Don't touch the mouse or the keyboard until it says Done.
cd /d "%~dp0"
set OUT=result-quick.txt
ver > %OUT%
for %%b in (64 32) do (
  call :run child-owner%%b.exe
  call :run filter-queue%%b.exe
  call :run last-move%%b.exe 200 move
  call :run last-move%%b.exe 200 wheel
  call :run ulw-failed%%b.exe windows
  call :run layered-parts%%b.exe windows 1 3
  call :run layered-parts%%b.exe windows 4 6
  call :run layered-parts%%b.exe windows 7 9
  call :run layered-parts%%b.exe windows 13 13
  call :run layered-parts%%b.exe windows 17 19
  call :run layered-parts%%b.exe windows 20 21
  call :run layered-parts%%b.exe windows 29 30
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
