/* The first waiter of a keyed mutex is stopped at the moment the mutex is
 * abandoned or released. Does the second waiter still get its answer?
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"

#define ROUNDS 40
#define CASE_MS 8000
#define SECOND_MS 600

/* What happens to the first waiter, right after the owner lets go. */
enum stop { NONE, KILL_PROCESS, KILL_THREAD, SUSPEND_AFTER, SUSPEND_BEFORE, TIMEOUT_RACE };
static const struct { const char *name; enum stop stop; BOOL release; UINT64 second_key; } cases[] =
{
    {"abandon_control", NONE, FALSE, 0},
    {"abandon_kill_process", KILL_PROCESS, FALSE, 0},
    {"abandon_kill_process_other_key", KILL_PROCESS, FALSE, 5},
    {"abandon_suspend_after", SUSPEND_AFTER, FALSE, 0},
    {"abandon_suspend_before", SUSPEND_BEFORE, FALSE, 0},
    {"abandon_timeout_race", TIMEOUT_RACE, FALSE, 0},
    {"release_kill_process", KILL_PROCESS, TRUE, 0},
    /* Last: Wine can hang here in ntdll, see the README. */
    {"abandon_kill_thread", KILL_THREAD, FALSE, 0},
};

static HANDLE spawn(kmt_handle global, HANDLE ready)
{
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi;
    WCHAR path[MAX_PATH], cmd[64];
    si.cb = sizeof(si);
    GetModuleFileNameW(NULL, path, MAX_PATH);
    swprintf(cmd, 64, L"relay %x %lx", global, (ULONG)(ULONG_PTR)ready);
    if (!CreateProcessW(path, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) return NULL;
    CloseHandle(pi.hThread);
    return pi.hProcess;
}

/* Returns the second waiter's status, or -2 when the setup failed. */
static LONG round_(int number, int n)
{
    enum stop stop = cases[number].stop;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    kmt_handle owner, h2 = 0, h3, global;
    HANDLE process = NULL, ready = CreateEventW(&sa, TRUE, FALSE, NULL);
    struct waiter first = {0}, second;
    LONG status;

    if (!(owner = kmt_create(&global)) || kmt_acquire(owner, 0, 500)) return -2;
    if (stop == KILL_PROCESS)
    {
        if (!(process = spawn(global, ready)) || WaitForSingleObject(ready, 5000) != WAIT_OBJECT_0) return -2;
        if (WaitForSingleObject(process, 60) != WAIT_TIMEOUT) return -2;
    }
    else
    {
        h2 = kmt_open(global);
        wait_start(&first, h2, 0, stop == TIMEOUT_RACE ? 80 : 5000);
        if (!wait_pending(&first, 30)) return -2;
    }
    h3 = kmt_open(global);
    wait_start(&second, h3, cases[number].second_key, SECOND_MS);
    if (!wait_pending(&second, 30)) return -2;

    if (stop == SUSPEND_BEFORE) SuspendThread(first.thread);
    if (stop == TIMEOUT_RACE) Sleep(10 + n % 20);
    if (cases[number].release) kmt_release(owner, 0);
    else kmt_destroy(owner);
    if (stop == KILL_PROCESS) TerminateProcess(process, 0);
    if (stop == KILL_THREAD) TerminateThread(first.thread, 0);
    if (stop == SUSPEND_AFTER) SuspendThread(first.thread);

    WaitForSingleObject(second.thread, SECOND_MS + 3000);
    status = second.status;
    if (stop == SUSPEND_AFTER || stop == SUSPEND_BEFORE) ResumeThread(first.thread);
    if (process) { WaitForSingleObject(process, 3000); CloseHandle(process); }
    else { WaitForSingleObject(first.thread, 6000); CloseHandle(first.thread); kmt_destroy(h2); }
    CloseHandle(second.thread);
    CloseHandle(ready);
    kmt_destroy(h3);
    if (cases[number].release) kmt_destroy(owner);
    return status;
}

static int run(int i)
{
    int n, success = 0, abandoned = 0, lost = 0, other = 0, setup = 0;
    DWORD start = GetTickCount();

    for (n = 0; n < ROUNDS && GetTickCount() - start < CASE_MS; ++n)
    {
        LONG status = round_(i, n);
        if (!status) ++success;
        else if (status == 0x80) ++abandoned;
        else if (status == 0x102) ++lost;
        else if (status == -2) ++setup;
        else ++other;
    }
    printf(" rounds=%d success=%d abandoned=%d timed_out=%d other=%d setup=%d\n", n, success, abandoned, lost, other, setup);
    return setup ? 4 : 0;
}

int main(int argc, char **argv)
{
    int i, failed = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    if (argc == 3)
    {
        kmt_handle local = kmt_open(strtoul(argv[1], NULL, 16));
        if (!local) return 5;
        SetEvent((HANDLE)(ULONG_PTR)strtoul(argv[2], NULL, 16));
        kmt_acquire(local, 0, 5000);
        Sleep(5000); /* Ends by TerminateProcess. */
        return 0;
    }
    if (argc == 2) TerminateProcess(GetCurrentProcess(), run(atoi(argv[1])));
    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i)
    {
        STARTUPINFOW si = {0};
        PROCESS_INFORMATION pi;
        WCHAR path[MAX_PATH], cmd[32];
        DWORD code = 0;
        BOOL hung = FALSE;
        si.cb = sizeof(si);
        GetModuleFileNameW(NULL, path, MAX_PATH);
        swprintf(cmd, 32, L"relay %d", i);
        printf("case=%s", cases[i].name);
        if (!CreateProcessW(path, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { printf(" setup=process\n"); ++failed; continue; }
        if (WaitForSingleObject(pi.hProcess, CASE_MS + 14000) != WAIT_OBJECT_0)
        {
            printf(" hung=1\n"); /* a result, not a setup failure */
            hung = TRUE;
            TerminateProcess(pi.hProcess, 98);
            WaitForSingleObject(pi.hProcess, 2000);
        }
        GetExitCodeProcess(pi.hProcess, &code);
        if (code && !hung) { printf(" exit=0x%08lx\n", code); ++failed; }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    printf("measurement=%s\n", failed ? "INCOMPLETE" : "COMPLETE");
    return failed ? 1 : 0;
}
