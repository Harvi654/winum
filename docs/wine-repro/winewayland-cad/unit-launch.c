/*
 * unit-launch - run a Wine test unit and name its main process
 *
 * Original, AI-assisted (Claude), LGPL-2.1-or-later.
 *
 * Usage: unit-launch.exe TEST.EXE UNIT
 *
 * Starts "TEST.EXE UNIT" suspended, writes "winum-main-pid: XXXX" (the
 * process ID as the Wine test framework prints it at the start of each
 * summary line) to stdout, resumes it and returns its exit status. A test
 * unit's child processes print their own summary lines with their own
 * process IDs, so scripts/compare-tests.py can tell the main process's
 * summary from a child's (used by scripts/test-wayland-zorder.sh). When the
 * main process has exited, it writes "winum-main-exit: N", its exit status:
 * a summary followed by a timeout or a kill has no such line.
 *
 * Build: x86_64-w64-mingw32-gcc -O2 -Wall -o unit-launch.exe unit-launch.c
 */
#include <windows.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    char cmd[2 * MAX_PATH + 64], line[64];
    DWORD status = 255, written;
    int len;

    if (argc != 3)
    {
        fprintf(stderr, "usage: unit-launch.exe TEST.EXE UNIT\n");
        return 255;
    }
    snprintf(cmd, sizeof(cmd), "\"%s\" %s", argv[1], argv[2]);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi))
    {
        fprintf(stderr, "unit-launch: CreateProcess failed, error %lu\n", GetLastError());
        return 255;
    }
    /* one write, before the unit prints anything */
    len = snprintf(line, sizeof(line), "winum-main-pid: %04x\n", (unsigned int)pi.dwProcessId);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), line, len, &written, NULL);
    ResumeThread(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &status);
    len = snprintf(line, sizeof(line), "winum-main-exit: %lu\n", status);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), line, len, &written, NULL);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return status;
}
