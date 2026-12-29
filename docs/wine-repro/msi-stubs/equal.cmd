@echo off
rem Runs measure9 on Windows with two equal volumes behind folders of a full drive. Makes three small virtual disks in
rem this folder, takes the letter V: for one, and removes them again. Run it as administrator in a VM.
rem
rem Original code, AI-assisted (Claude). LGPL-2.1-or-later.
cd /d "%~dp0"
if exist V:\ (
    echo V: is in use
    exit /b 1
)
set failed=1
call diskpart.cmd make v 32 vhd mbr "assign letter=V"
if errorlevel 1 goto clean
mkdir V:\p V:\q
call diskpart.cmd make p 32 vhd mbr "assign mount=V:\p"
if errorlevel 1 goto clean
call diskpart.cmd make q 32 vhd mbr "assign mount=V:\q"
if errorlevel 1 goto clean
set failed=0
for %%a in (64 32) do (
    measure9-%%a.exe V:\ V:\p V:\q > measure9-%%a.txt 2>&1
    if errorlevel 1 set failed=1
    del V:\root V:\p\same V:\p\x V:\p\y 2>nul
    rmdir V:\p\x V:\p\y 2>nul
)
:clean
call diskpart.cmd remove p vhd
call diskpart.cmd remove q vhd
call diskpart.cmd remove v vhd
if exist script.txt del script.txt
if %failed%==1 echo the measurement is not complete
exit /b %failed%
