@echo off
rem Runs measure7-64.exe on Windows with volumes behind folders of a drive. Makes five small virtual disks in this
rem folder, takes the letters V: and W: for them, and removes them again. Run it as administrator in a VM.
rem
rem Original code, AI-assisted (Claude). LGPL-2.1-or-later.
cd /d "%~dp0"
for %%d in (V W) do if exist %%d:\ (
    echo %%d: is in use
    exit /b 1
)
for %%d in (a b) do if exist %%d (
    echo the folder %%d is there already
    exit /b 1
)
set failed=1
mkdir a b
call diskpart.cmd make a 24 vhd mbr "assign mount=%~dp0a"
if errorlevel 1 goto clean
call diskpart.cmd make b 24 vhd mbr "assign mount=%~dp0b"
if errorlevel 1 goto clean
call diskpart.cmd make v 32 vhd mbr "assign letter=V"
if errorlevel 1 goto clean
mkdir V:\m
call diskpart.cmd make m 200 vhd mbr "assign mount=V:\m"
if errorlevel 1 goto clean
call diskpart.cmd make w 3145728 vhdx gpt "assign letter=W"
if errorlevel 1 goto clean
set failed=0
measure7-64.exe volumes "%~dp0a" "%~dp0b" V:\ V:\m > volumes.txt 2>&1
if errorlevel 1 set failed=1
measure7-64.exe large W:\ > large.txt 2>&1
if errorlevel 1 set failed=1
:clean
call diskpart.cmd remove m vhd
call diskpart.cmd remove a vhd
call diskpart.cmd remove b vhd
call diskpart.cmd remove v vhd
call diskpart.cmd remove w vhdx
rmdir a b
if exist script.txt del script.txt
if %failed%==1 echo the measurement is not complete
exit /b %failed%
