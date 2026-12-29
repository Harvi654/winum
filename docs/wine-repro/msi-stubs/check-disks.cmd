@echo off
rem Checks that equal.cmd and disks.cmd leave alone what they have not made, and that they measure when V: and W: are
rem free. Makes the folder "other" and the file disk-v.vhd here for it. Run it as administrator in a VM, in a folder
rem of its own with the scripts and the programs. Prints what happened.
rem
rem Original code, AI-assisted (Claude). LGPL-2.1-or-later.
cd /d "%~dp0"
if exist V:\ (
    echo V: is in use
    exit /b 1
)
if exist disk-v.vhd (
    echo disk-v.vhd is there already
    exit /b 1
)
echo == V: is in use
mkdir other
echo keep> other\keep.txt
subst V: "%~dp0other"
call equal.cmd
echo equal.cmd returned %errorlevel%
call disks.cmd
echo disks.cmd returned %errorlevel%
echo keep.txt says:
type V:\keep.txt
subst V: /D
del other\keep.txt
rmdir other
echo == a file with the name of the disk is there
echo mine> disk-v.vhd
call equal.cmd
echo equal.cmd returned %errorlevel%
echo disk-v.vhd says:
type disk-v.vhd
del disk-v.vhd
echo == the letters are free
call equal.cmd
echo equal.cmd returned %errorlevel%
call disks.cmd
echo disks.cmd returned %errorlevel%
if exist V:\ echo V: is still there
if exist W:\ echo W: is still there
echo == files
dir /b
