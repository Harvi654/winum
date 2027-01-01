# What the exit code of a program says on Linux

AutoCAD 2027 ends with `autocad_exit=96` in the output of [l4.sh](../winewayland-inventor/l4.sh), from the first tests on.

Linux gives the shell only the last 8 bits of an exit code. [exit-code.c](exit-code.c) ends in five ways with five different codes, `0x52345660`, `0x12345660`, `0x22345660`, `0x32345660`, and a fifth process is ended by another one with `0x42345660`. Measured 2027-01-01 with the consolidated series:

| | The shell sees | Another Windows program sees |
| --- | --- | --- |
| return from main, exit(), ExitProcess(), TerminateProcess() on itself | **96, each time** | not measured |
| ended by another process | not measured | 0x42345660 |

So **96 is every code that ends with 60 in hex.** It can be a small number, or an NTSTATUS or HRESULT of which the rest is lost.

To see the whole code, `L4_TRACE=exit` records the calls that end a process, and [exit-report.py](../winewayland-inventor/exit-report.py) prints them: which call, the whole code, the module that the call came from, and how long the process lived after it. With the program above it gives the codes of the source.

**[?]** What AutoCAD's code is, and whether it gives the same one on Windows. To be measured.

Build: `x86_64-w64-mingw32-gcc -O1 -o exit-code.exe exit-code.c`. Ways: `return`, `exit`, `exitprocess`, `terminate`, `other`. For `other` the file has to be called ex.exe.
