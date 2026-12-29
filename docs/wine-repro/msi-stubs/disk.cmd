rem Small virtual disks for the measurements, called by disks.cmd and equal.cmd:
rem
rem   call disk.cmd make   <name> <size in MB> <vhd or vhdx> <mbr or gpt> "<assign ...>"
rem   call disk.cmd remove <name> <vhd or vhdx>
rem
rem The file belongs to this run when disk-<name>.made is there. A file that was there before is never used or deleted.
rem
rem Original code, AI-assisted (Claude). LGPL-2.1-or-later.
goto %1

:make
if exist "%~dp0disk-%2.%4" (
    echo disk-%2.%4 is there already
    exit /b 1
)
(
echo create vdisk file="%~dp0disk-%2.%4" maximum=%3 type=expandable
echo attach vdisk
echo convert %5
echo create partition primary
echo format fs=ntfs quick label=winum-%2
echo %~6
) > "%~dp0script.txt"
echo made > "%~dp0disk-%2.made"
"%SystemRoot%\System32\diskpart.exe" /s "%~dp0script.txt" >> "%~dp0disks.txt"
if errorlevel 1 (
    echo diskpart failed for disk %2, see disks.txt
    exit /b 1
)
exit /b 0

:remove
if not exist "%~dp0disk-%2.made" exit /b 0
(
echo select vdisk file="%~dp0disk-%2.%3"
echo detach vdisk
) > "%~dp0script.txt"
"%SystemRoot%\System32\diskpart.exe" /s "%~dp0script.txt" >> "%~dp0disks.txt"
if exist "%~dp0disk-%2.%3" del "%~dp0disk-%2.%3"
del "%~dp0disk-%2.made"
exit /b 0
