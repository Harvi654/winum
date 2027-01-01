# What the exit code of a program says on Linux

AutoCAD 2027 ends with `autocad_exit=96` in the output of [l4.sh](../winewayland-inventor/l4.sh), from the first tests on.

Linux gives the shell only the last 8 bits of an exit code. [exit-code.c](exit-code.c) ends in five ways with five different codes, `0x52345660`, `0x12345660`, `0x22345660`, `0x32345660`, and a fifth process is ended by another one with `0x42345660`. Measured 2027-01-01 with the consolidated series:

| | The shell sees | Another Windows program sees |
| --- | --- | --- |
| return from main, exit(), ExitProcess(), TerminateProcess() on itself | **96, each time** | not measured |
| ended by another process | not measured | 0x42345660 |

So **96 is every code that ends with 60 in hex.** It can be a small number, or an NTSTATUS or HRESULT of which the rest is lost.

To see the whole code, `L4_TRACE=exit` records the calls that end a process, and [exit-report.py](../winewayland-inventor/exit-report.py) prints them: which call, the whole code, the module that the call came from, and how long the process lived after it. With the program above it gives the codes of the source.

## AutoCAD

Measured by the maintainer with step30, 2027-01-01, 30 s, started and closed:

```
processes of acad.exe: 1
  1: ExitProcess code=0x0000f060 (96 for Linux), near ucrtbase.dll, 0.0 s before its last line
```

- **AutoCAD ends by itself,** by the usual way through the C runtime. Nothing else ends it, and it isn't a crash.
- **0xF060 is the value of SC_CLOSE,** the command of Windows that closes a window. An NTSTATUS or HRESULT of a failure would have its highest bits set.
- **[?]** That AutoCAD gives the command it was closed with as its exit code. It would explain why two earlier builds had 0, if it was closed in another way there. Whether Windows gives the same code isn't measured.
- Saving, opening again and starting again are right, and no recovery is offered. So nothing says that anything is wrong here.

Build: `x86_64-w64-mingw32-gcc -O1 -o exit-code.exe exit-code.c`. Ways: `return`, `exit`, `exitprocess`, `terminate`, `other`. For `other` the file has to be called ex.exe.
