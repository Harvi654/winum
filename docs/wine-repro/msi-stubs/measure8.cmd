@echo off
rem Runs measure8. Run it as administrator in a VM.
cd /d "%~dp0"
mkdir run8
cd run8
..\measure8-64.exe > ..\measure8-64.txt 2>&1
..\measure8-32.exe > ..\measure8-32.txt 2>&1
cd ..
rmdir run8
