/* Does a waiter whose timeout has passed still get the mutex?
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
    "control_expired_and_resumed", "expired_then_released", "expired_then_second_waiter",
    "expired_then_closed", "expired_then_abandoned", "expired_then_thread_killed",
    "zero_held", "zero_wrong_key", "zero_free", "zero_behind_waiter", "race",
};

/* The waiter is suspended, so its timeout passes while its thread cannot run. */
static BOOL expire(struct full *w, kmt_handle local)
{
    if (!start(w, local, 0, 400)) return FALSE;
    SuspendThread(w->thread);
    Sleep(700);
    return w->status == -1;
}

static int run(int number)
{
    kmt_handle h1, h2, h3, h4, global;
    struct full a, b;

    if (!(h1 = kmt_create(&global)) || kmt_acquire(h1, 0, 500)) return 3;
    h2 = kmt_open(global);
    h3 = kmt_open(global);
    h4 = kmt_open(global);

    switch (number)
    {
    case 0:
        if (!expire(&a, h2)) return 4;
        ResumeThread(a.thread);
        show("a", &a);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" fresh=0x%lx", now(h4, 0, 300));
        break;
    case 1:
        if (!expire(&a, h2)) return 4;
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" newcomer=0x%lx", now(h4, 0, 300));
        ResumeThread(a.thread);
        show("a", &a);
        printf(" release_h2=0x%lx", release_full(h2, 0, 8, 0xa2));
        break;
    case 2:
        if (!expire(&a, h2) || !start(&b, h3, 0, 3000)) return 4;
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" b_waits=%d", WaitForSingleObject(b.thread, 300) == WAIT_TIMEOUT);
        ResumeThread(a.thread);
        show("a", &a);
        printf(" release_h2=0x%lx", release_full(h2, 0, 8, 0xa2));
        show("b", &b);
        break;
    case 3:
        if (!expire(&a, h2)) return 4;
        printf(" close=0x%lx", kmt_destroy(h2));
        ResumeThread(a.thread);
        show("a", &a);
        break;
    case 4:
        if (!expire(&a, h2)) return 4;
        printf(" close_owner=0x%lx", kmt_destroy(h1));
        ResumeThread(a.thread);
        show("a", &a);
        printf(" fresh=0x%lx", now(h4, 0, 300));
        break;
    case 5:
        if (!expire(&a, h2)) return 4;
        TerminateThread(a.thread, 0);
        printf(" ended=%d", WaitForSingleObject(a.thread, 2000) == WAIT_OBJECT_0);
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" fresh=0x%lx", now(h4, 0, 300));
        break;
    case 6:
        printf(" zero=0x%lx", now(h2, 0, 0));
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" fresh=0x%lx", now(h4, 0, 300));
        break;
    case 7:
        printf(" release=0x%lx", release_full(h1, 5, 7, 0xa1));
        printf(" zero=0x%lx", now(h2, 0, 0));
        printf(" zero_5=0x%lx", now(h4, 5, 0));
        break;
    case 8:
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        printf(" zero=0x%lx", now(h2, 0, 0));
        printf(" fresh=0x%lx", now(h4, 0, 0));
        break;
    case 9: /* another request for the same key waits already */
        if (!start(&a, h2, 0, 3000)) return 4;
        printf(" zero=0x%lx", now(h3, 0, 0));
        printf(" release=0x%lx", release_full(h1, 0, 7, 0xa1));
        show("a", &a);
        break;
    case 10: /* the release comes at about the time the timeout ends */
    {
        int i, got = 0, late = 0, lost = 0, both = 0, other = 0;
        for (i = 0; i < 200; ++i)
        {
            LONG probe;
            memset(&a, 0, sizeof(a));
            a.local = h2;
            a.timeout = 30;
            a.status = -1;
            if (!(a.thread = CreateThread(NULL, 0, full_thread, &a, 0, NULL))) return 3;
            Sleep(20 + i % 25);
            release_full(h1, 0, 7, 0xa1);
            if (WaitForSingleObject(a.thread, 5000)) return 4;
            CloseHandle(a.thread);
            probe = now(h4, 0, 0);
            if (!a.status && probe == WAIT_TIMEOUT) ++got;
            else if (a.status == WAIT_TIMEOUT && !probe) ++late;
            else if (a.status == WAIT_TIMEOUT && probe == WAIT_TIMEOUT) ++lost;
            else if (!a.status && !probe) ++both;
            else ++other;
            release_full(!a.status ? h2 : h4, 0, 7, 0xa1);
            if (now(h1, 0, 500)) return 4;
        }
        printf(" lost=%d both=%d other=%d", lost, both, other);
        printf("\ninfo=race got=%d late=%d", got, late);
        break;
    }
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
        swprintf(cmd, 32, L"timeout %d", i);
        printf("case=%s", names[i]);
        if (!CreateProcessW(path, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) { printf(" setup=process\n"); ++failed; continue; }
        if (WaitForSingleObject(pi.hProcess, 30000) != WAIT_OBJECT_0) { TerminateProcess(pi.hProcess, 98); WaitForSingleObject(pi.hProcess, 2000); }
        GetExitCodeProcess(pi.hProcess, &code);
        if (code) printf(" exit=0x%08lx\n", code);
        if (code == 3 || code == 4) ++failed; /* setup, not a result */
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    printf("measurement=%s\n", failed ? "INCOMPLETE" : "COMPLETE");
    return failed ? 1 : 0;
}
