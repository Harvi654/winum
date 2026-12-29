@echo off
rem Runs measure7-64.exe on Windows with volumes behind folders of a drive. Makes five small virtual disks in this
rem folder, takes the letters V: and W: for them, and removes everything again. Run it as administrator in a VM.
rem
rem Original code, AI-assisted (Claude). LGPL-2.1-or-later.
cd /d "%~dp0"
if exist V:\ echo V: is in use & exit /b 1
if exist W:\ echo W: is in use & exit /b 1
mkdir a b
call :disk a 24 vhd mbr "assign mount=%~dp0a"
call :disk b 24 vhd mbr "assign mount=%~dp0b"
call :disk v 32 vhd mbr "assign letter=V"
mkdir V:\m
call :disk m 200 vhd mbr "assign mount=V:\m"
call :disk w 3145728 vhdx gpt "assign letter=W"
measure7-64.exe volumes "%~dp0a" "%~dp0b" V:\ V:\m > volumes.txt 2>&1
measure7-64.exe large W:\ > large.txt 2>&1
call :remove m vhd
call :remove a vhd
call :remove b vhd
call :remove v vhd
call :remove w vhdx
rmdir a b
del script.txt
exit /b 0

:disk
(
echo create vdisk file="%~dp0disk-%1.%3" maximum=%2 type=expandable
echo attach vdisk
echo convert %4
echo create partition primary
echo format fs=ntfs quick label=winum-%1
echo %~5
) > script.txt
diskpart /s script.txt >> disks.txt
exit /b

:remove
(
echo select vdisk file="%~dp0disk-%1.%2"
echo detach vdisk
) > script.txt
diskpart /s script.txt >> disks.txt
del "%~dp0disk-%1.%2"
exit /b
