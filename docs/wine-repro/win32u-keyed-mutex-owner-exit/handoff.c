/* Who gets a released keyed mutex, and when is the result of a waiter fixed?
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"

struct full { HANDLE thread; kmt_handle local; UINT64 key, fence; UINT data, size; DWORD timeout; volatile LONG status; };

static LONG acquire_full(struct full *w)
{
    LARGE_INTEGER timeout;
    struct acquire2 args = {0};
    LONG status;
    timeout.QuadPart = w->timeout * (LONGLONG)-10000;
    w->data = 0x55;
    args.local = w->local;
    args.key = w->key;
    args.timeout = &timeout;
    args.fence = 0x66;
    args.data = &w->data;
    args.size = sizeof(w->data);
    status = p_acquire(&args);
    w->fence = args.fence;
    w->size = args.size;
    return status;
}

static DWORD WINAPI full_thread(void *arg)
{
    struct full *w = arg;
    w->status = acquire_full(w);
    return 0;
}

static BOOL start(struct full *w, kmt_handle local, UINT64 key, DWORD timeout)
{
    memset(w, 0, sizeof(*w));
    w->local = local;
    w->key = key;
    w->timeout = timeout;
    w->status = -1;
    w->thread = CreateThread(NULL, 0, full_thread, w, 0, NULL);
    return local && WaitForSingleObject(w->thread, 100) == WAIT_TIMEOUT;
}

static LONG release_full(kmt_handle local, UINT64 key, UINT64 fence, UINT data)
{
    struct release2 args = {local, key, fence, &data, sizeof(data)};
    return p_release(&args);
}

static void show(const char *name, struct full *w)
{
    if (WaitForSingleObject(w->thread, 5000) != WAIT_OBJECT_0) printf(" %s=stuck", name);
    else printf(" %s=0x%lx/fence=%x/data=%x/size=%u", name, w->status, (UINT)w->fence, w->data, w->size);
}

static LONG now(kmt_handle local, UINT64 key, DWORD timeout)
{
    struct full w = {0};
    w.local = local;
    w.key = key;
    w.timeout = timeout;
    return acquire_full(&w);
}

static const char *const names[] =
{
    "release_to_suspended", "release_after_dead_waiter", "order_of_three", "order_mixed_keys",
    "two_threads_one_handle", "two_threads_one_handle_close", "closed_waiter_output",
    "result_after_second_release", "granted_then_closed", "granted_then_timeout",
    "granted_then_acquire", "granted_then_thread_killed", "granted_then_thread_killed_close",
};

static int run(int number)
{
    kmt_handle h1, h2, h3, h4, global;
    struct full a, b, c;

    if (!(h1 = kmt_create(&global)) || kmt_acquire(h1, 0, 500)) return 3;
    h2 = kmt_open(global);
    h3 = kmt_open(global);
    h4 = kmt_open(global);

    switch (number)
    {
    case 0: /* the first waiter cannot run when the mutex is released */
        if (!start(&a, h2, 0, 4000) || !start(&b, h3, 0, 1000)) return 4;
        SuspendThread(a.thread);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" newcomer=0x%lx", now(h4, 0, 0));
        show("b", &b);
        ResumeThread(a.thread);
        show("a", &a);
        break;
    case 1: /* the first waiter's thread is gone */
        if (!start(&a, h2, 0, 4000) || !start(&b, h3, 0, 1000)) return 4;
        TerminateThread(a.thread, 0);
        printf(" ended=%d", WaitForSingleObject(a.thread, 2000) == WAIT_OBJECT_0);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        show("b", &b);
        printf(" fresh=0x%lx", now(h4, 0, 300));
        break;
    case 2:
        if (!start(&a, h2, 0, 4000) || !start(&b, h3, 0, 4000) || !start(&c, h4, 0, 4000)) return 4;
        printf(" release=0x%lx", release_full(h1, 0, 1, 0xa1));
        Sleep(200);
        printf(" first=%ld/%ld/%ld", a.status, b.status, c.status);
        if (!a.status) release_full(h2, 0, 2, 0xa2);
        Sleep(200);
        printf(" second=%ld/%ld/%ld", a.status, b.status, c.status);
        if (!b.status) release_full(h3, 0, 3, 0xa3);
        show("c", &c);
        break;
    case 3: /* the waiter for the released key is not the first one */
        if (!start(&a, h2, 5, 1500) || !start(&b, h3, 0, 1500)) return 4;
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        show("b", &b);
        printf(" release_5=0x%lx", release_full(h3, 5, 8, 0xa2));
        show("a", &a);
        break;
    case 4: /* the handle owns the mutex while a second thread waits through it */
        if (!start(&a, h2, 0, 4000) || !start(&b, h2, 0, 1500)) return 4;
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        show("a", &a);
        printf(" b_pending=%d", WaitForSingleObject(b.thread, 300) == WAIT_TIMEOUT);
        printf(" release_h2=0x%lx", release_full(h2, 0, 8, 0xa2));
        show("b", &b);
        break;
    case 5:
        if (!start(&a, h2, 0, 2000) || !start(&b, h2, 5, 2000)) return 4;
        printf(" close=0x%lx", kmt_destroy(h2));
        show("a", &a);
        show("b", &b);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        break;
    case 6:
        release_full(h1, 0, 7, 0xa1);
        now(h1, 0, 100);
        if (!start(&a, h2, 0, 2000)) return 4;
        kmt_destroy(h2);
        show("a", &a);
        break;
    case 7: /* another thread passes the mutex on before the waiter runs */
        if (!start(&a, h2, 0, 1500)) return 4;
        SuspendThread(a.thread);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" release_h2=0x%lx", release_full(h2, 0, 8, 0xa2));
        printf(" newcomer=0x%lx", now(h4, 0, 300));
        ResumeThread(a.thread);
        show("a", &a);
        break;
    case 8: /* the handle is closed after the mutex was given to it */
        if (!start(&a, h2, 0, 1500)) return 4;
        SuspendThread(a.thread);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" close=0x%lx", kmt_destroy(h2));
        ResumeThread(a.thread);
        show("a", &a);
        printf(" fresh=0x%lx", now(h4, 0, 300));
        break;
    case 9: /* the timeout passes after the mutex was given to it */
        if (!start(&a, h2, 0, 500)) return 4;
        SuspendThread(a.thread);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        Sleep(700);
        ResumeThread(a.thread);
        show("a", &a);
        printf(" fresh=0x%lx", now(h4, 0, 300));
        break;
    case 10: /* a second request through the handle, before the waiter runs */
        if (!start(&a, h2, 0, 1500)) return 4;
        SuspendThread(a.thread);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" acquire_h2=0x%lx", now(h2, 0, 300));
        ResumeThread(a.thread);
        show("a", &a);
        break;
    case 11: /* the waiter's thread never runs again */
    case 12:
        if (!start(&a, h2, 0, 1500)) return 4;
        SuspendThread(a.thread);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        TerminateThread(a.thread, 0);
        printf(" ended=%d", WaitForSingleObject(a.thread, 2000) == WAIT_OBJECT_0);
        printf(" newcomer=0x%lx", now(h4, 0, 300));
        if (number == 11) printf(" release_h2=0x%lx", release_full(h2, 0, 8, 0xa2));
        else printf(" close_h2=0x%lx", kmt_destroy(h2));
        printf(" fresh=0x%lx", now(h4, 0, 300));
        break;
    }
    printf("\n");
    return 0;
}

int main(int argc, char **argv)
{
    int i, failed = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    if (argc == 2)
    {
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
        swprintf(cmd, 32, L"handoff %d", i);
        printf("case=%s", names[i]);
        if (!CreateProcessW(path, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { printf(" setup=process\n"); ++failed; continue; }
        if (WaitForSingleObject(pi.hProcess, 20000) != WAIT_OBJECT_0) { TerminateProcess(pi.hProcess, 98); WaitForSingleObject(pi.hProcess, 2000); }
        GetExitCodeProcess(pi.hProcess, &code);
        if (code) printf(" exit=0x%08lx\n", code);
        if (code == 3 || code == 4) ++failed; /* setup, not a result */
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    printf("measurement=%s\n", failed ? "INCOMPLETE" : "COMPLETE");
    return failed ? 1 : 0;
}
