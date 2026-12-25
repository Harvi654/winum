/* What stays behind when waiting threads are killed and their process lives on?
 * Counts the handles of the process and the ended threads that still exist.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"
#include <psapi.h>

#define ROUNDS 40
#define ENDED 0x77

struct wait { HANDLE started; kmt_handle local; DWORD timeout; volatile LONG status; };

static DWORD WINAPI acquire_thread(void *arg)
{
    struct wait *w = arg;
    SetEvent(w->started);
    w->status = kmt_acquire(w->local, 0, w->timeout);
    return ENDED;
}

static HANDLE never;
static DWORD hold;

static DWORD WINAPI event_thread(void *arg)
{
    struct wait *w = arg;
    SetEvent(w->started);
    WaitForSingleObject(never, 60000);
    return ENDED;
}

static DWORD ids[ROUNDS];

/* GetProcessHandleCount() always returns the same in Wine, so try the values. */
static DWORD handles(void)
{
    DWORD count = 0, flags;
    UINT_PTR value;
    for (value = 4; value < 0x4000; value += 4)
        if (GetHandleInformation((HANDLE)value, &flags)) ++count;
    return count;
}

/* An ended thread can be opened as long as something still refers to it. */
static BOOL exists(DWORD id)
{
    HANDLE thread = OpenThread(THREAD_QUERY_INFORMATION, FALSE, id);
    DWORD code = 0;
    BOOL ret;
    if (!thread) return FALSE;
    ret = GetExitCodeThread(thread, &code) && code == ENDED;
    CloseHandle(thread);
    return ret;
}

static void show(const char *stage, DWORD base)
{
    int i, alive = 0;
    Sleep(100);
    for (i = 0; i < ROUNDS; ++i) alive += exists(ids[i]);
    printf(" %s=%ld/%d", stage, (LONG)(handles() - base), alive);
}

static const char *const names[] =
{
    "control_probe", "control_event_wait_killed", "control_timed_out", "control_acquired",
    "killed_pending", "killed_pending_own_handle", "killed_granted", "killed_granted_closed",
};

static int run(int number)
{
    kmt_handle h1, h2, global;
    PROCESS_MEMORY_COUNTERS before = {0}, after = {0};
    DWORD base;
    int i, bad = 0;

    if (!(h1 = kmt_create(&global)) || kmt_acquire(h1, 0, 500) || !(h2 = kmt_open(global))) return 3;
    never = CreateEventW(NULL, TRUE, FALSE, NULL);

    /* round -1 fills the caches and is not counted */
    for (base = 0, i = -1; i < ROUNDS; ++i)
    {
        struct wait w = {0};
        kmt_handle used = h2;
        HANDLE thread;
        DWORD id;

        if (!i)
        {
            base = handles();
            GetProcessMemoryInfo(GetCurrentProcess(), &before, sizeof(before));
        }
        if (number == 5 || number == 7) used = kmt_open(global);
        w.local = used;
        w.status = -1;
        w.timeout = number == 2 ? 20 : 30000;
        w.started = CreateEventW(NULL, TRUE, FALSE, NULL);
        thread = CreateThread(NULL, 0, number < 2 ? event_thread : acquire_thread, &w, 0, &id);
        if (!thread || WaitForSingleObject(w.started, 5000)) return 3;
        if (number != 2 && WaitForSingleObject(thread, 50) != WAIT_TIMEOUT) ++bad;

        if (number == 3)
        {
            if (kmt_release(h1, 0)) ++bad;
        }
        else if (number >= 6)
        {
            SuspendThread(thread);
            if (kmt_release(h1, 0)) ++bad;
        }
        if (number != 2 && number != 3) TerminateThread(thread, ENDED);
        if (WaitForSingleObject(thread, 5000)) return 4;
        if (number == 2 && w.status != WAIT_TIMEOUT) ++bad;
        if (number == 3 && w.status) ++bad;
        if (i >= 0) ids[i] = id;

        /* give the mutex back to the first handle, or start with a new one */
        if ((number == 3 || number == 6) && (kmt_release(h2, 0) || kmt_acquire(h1, 0, 500))) ++bad;
        if (number == 5) kmt_destroy(used);
        if (number == 7)
        {
            kmt_destroy(used);
            if (kmt_acquire(h1, 0, 500) != 0x80) ++bad;
            kmt_destroy(h1);
            kmt_destroy(h2);
            if (!(h1 = kmt_create(&global)) || kmt_acquire(h1, 0, 500) || !(h2 = kmt_open(global))) return 3;
        }
        CloseHandle(w.started);
        if (number) CloseHandle(thread);
    }

    printf(" bad=%d", bad);
    show("rounds", base);
    Sleep(hold); /* time to look at the server from outside */
    printf(" release=0x%lx", kmt_release(h1, 0));
    printf(" fresh=0x%lx", kmt_acquire(h1, 0, 500));
    kmt_destroy(h2);
    show("waiter_closed", base);
    kmt_destroy(h1);
    show("all_closed", base);
    GetProcessMemoryInfo(GetCurrentProcess(), &after, sizeof(after));
    printf("\ninfo=%s paged=%ld nonpaged=%ld\n", names[number],
           (LONG)(after.QuotaPagedPoolUsage - before.QuotaPagedPoolUsage),
           (LONG)(after.QuotaNonPagedPoolUsage - before.QuotaNonPagedPoolUsage));
    return 0;
}

int main(int argc, char **argv)
{
    int i, failed = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    if (argc >= 2)
    {
        if (argc == 3) hold = atoi(argv[2]);
        i = run(atoi(argv[1]));
        TerminateProcess(GetCurrentProcess(), i);
    }
    printf("rounds=%d values=handles/threads\n", ROUNDS);
    for (i = 0; i < (int)(sizeof(names) / sizeof(names[0])); ++i)
    {
        STARTUPINFOW si = {0};
        PROCESS_INFORMATION pi;
        WCHAR path[MAX_PATH], cmd[32];
        DWORD code = 0;
        si.cb = sizeof(si);
        GetModuleFileNameW(NULL, path, MAX_PATH);
        swprintf(cmd, 32, L"leak %d", i);
        printf("case=%s", names[i]);
        if (!CreateProcessW(path, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { printf(" setup=process\n"); ++failed; continue; }
        if (WaitForSingleObject(pi.hProcess, 30000) != WAIT_OBJECT_0)
        {
            printf(" hung=1");
            TerminateProcess(pi.hProcess, 98);
            WaitForSingleObject(pi.hProcess, 2000);
        }
        GetExitCodeProcess(pi.hProcess, &code);
        if (code) { printf(" exit=0x%08lx\n", code); ++failed; }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    printf("measurement=%s\n", failed ? "INCOMPLETE" : "COMPLETE");
    return failed ? 1 : 0;
}
