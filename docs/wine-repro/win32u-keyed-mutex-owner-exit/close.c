/* A local keyed mutex handle is closed while another thread waits through it.
 * Every case runs in its own process, so that a crash is a result too.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"

static const char *const names[] =
{
    "close_then_release", "close_then_abandon", "close_then_timeout",
    "close_reuse_same_mutex", "close_reuse_other_mutex",
    "close_two_waiters_abandon", "close_two_waiters_release",
};

static void report(const char *name, struct waiter *w)
{
    if (WaitForSingleObject(w->thread, 4000) == WAIT_OBJECT_0) printf(" %s=0x%08lx/%s", name, w->status, w->ms < w->timeout - 100 ? "prompt" : "timed_out");
    else printf(" %s=stuck", name);
}

/* h1 holds the mutex. b waits through h2, c through h3 in the last cases. */
static int run(int number)
{
    kmt_handle h1, h2, h3 = 0, other = 0, reused = 0, extra[64], global, other_global;
    struct waiter b, c;
    DWORD start;
    LONG status;
    int count = 0;

    if (!(h1 = kmt_create(&global)) || !(h2 = kmt_open(global)) || kmt_acquire(h1, 0, 500)) return 3;
    if (!(other = kmt_create(&other_global))) return 3;
    wait_start(&b, h2, 0, number == 2 ? 1000 : 2500);
    if (!wait_pending(&b, 150)) return 4;
    if (number >= 5)
    {
        h3 = kmt_open(global);
        wait_start(&c, h3, 0, 2500);
        if (!wait_pending(&c, 150)) return 4;
    }
    start = GetTickCount();
    status = kmt_destroy(h2);
    printf(" close=0x%08lx/%s", status, GetTickCount() - start < 200 ? "prompt" : "blocked");
    /* Does closing alone end the wait? */
    printf(" waiter=%s", wait_pending(&b, 300) ? "pending" : "returned");
    if (number == 3 || number == 4)
    {
        /* New handles until the closed value comes back. */
        for (count = 0; count < 64 && !reused; ++count)
        {
            extra[count] = kmt_open(number == 3 ? global : other_global);
            if (extra[count] == h2) reused = h2;
        }
        printf(" reused=%d", !!reused);
    }
    if (number == 1 || number == 5) printf(" destroy_owner=0x%08lx", kmt_destroy(h1));
    else if (number != 2) printf(" release_owner=0x%08lx", kmt_release(h1, 0));
    report("b", &b);
    if (number >= 5) report("c", &c);
    if (count)
    {
        /* Did the finished wait lock a mutex through a handle it never used?
         * Only the owning handle can release, see handle.c. */
        int stray = 0;
        printf(" other=0x%08lx", kmt_acquire(other, 0, 300));
        while (count--) if (!kmt_release(extra[count], 0)) ++stray;
        printf(" stray_owner=%d", stray);
    }
    h2 = kmt_open(global);
    status = kmt_acquire(h2, 0, 300);
    printf(" fresh=0x%08lx\n", status);
    return 0;
}

int main(int argc, char **argv)
{
    int i, failed = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    if (argc == 2)
    {
        /* No cleanup, a waiter may still use the handles. */
        i = run(atoi(argv[1]));
        TerminateProcess(GetCurrentProcess(), i);
    }
    for (i = 0; i < (int)(sizeof(names) / sizeof(names[0])); ++i)
    {
        STARTUPINFOW si = {0};
        PROCESS_INFORMATION pi;
        WCHAR path[MAX_PATH], cmd[32];
        DWORD code = 0;
        si.cb = sizeof(si);
        GetModuleFileNameW(NULL, path, MAX_PATH);
        swprintf(cmd, 32, L"close %d", i);
        printf("case=%s", names[i]);
        if (!CreateProcessW(path, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { printf(" setup=process\n"); ++failed; continue; }
        if (WaitForSingleObject(pi.hProcess, 15000) != WAIT_OBJECT_0) { TerminateProcess(pi.hProcess, 98); WaitForSingleObject(pi.hProcess, 2000); }
        GetExitCodeProcess(pi.hProcess, &code);
        if (code) printf(" exit=0x%08lx\n", code);
        if (code == 3 || code == 4) ++failed; /* setup, not a result */
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    printf("measurement=%s\n", failed ? "INCOMPLETE" : "COMPLETE");
    return failed ? 1 : 0;
}
