@echo off
rem The measurements of the review of 2026-12-29. Run it as administrator in a VM.
cd /d "%~dp0"
mkdir run6 run7
cd run6
..\measure6-64.exe > ..\measure6-64.txt 2>&1
..\measure6-32.exe > ..\measure6-32.txt 2>&1
cd ..\run7
..\measure7-64.exe > ..\measure7-64.txt 2>&1
..\measure7-32.exe > ..\measure7-32.txt 2>&1
cd ..
rmdir run6 run7
call disks.cmd
