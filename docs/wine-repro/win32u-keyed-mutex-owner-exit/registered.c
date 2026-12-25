/* Can a newcomer overtake a waiter that is known to be waiting? The Wine test has to guess by time,
 * and tries again. This program looks first, and never tries again.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"

#define ROUNDS 200
#define MAX_VALUE 0x4000
#define WAITING 5 /* public thread state */

struct thread_info { LARGE_INTEGER times[3]; ULONG wait_time; void *start; HANDLE process, thread;
                     LONG priority, base; ULONG switches, state, reason; };
struct process_info { ULONG next, threads; BYTE reserved[48]; void *name[2]; LONG base; HANDLE process; };

static LONG (WINAPI *p_query)(int, void *, ULONG, ULONG *);
static BOOL is_wine;
static HANDLE never;

static BOOL valid(UINT_PTR value)
{
    DWORD flags;
    return GetHandleInformation((HANDLE)value, &flags);
}

static UINT_PTR count_handles(void)
{
    UINT_PTR value, count = 0;
    for (value = 4; value < MAX_VALUE; value += 4) count += valid(value);
    return count;
}

/* Windows. The state of a thread and how often it ran. */
static BOOL thread_state(DWORD id, ULONG *state, ULONG *switches)
{
    static BYTE buffer[4 << 20];
    struct process_info *process = (void *)buffer;
    ULONG i;
    if (p_query(5, buffer, sizeof(buffer), NULL)) return FALSE;
    for (;; process = (void *)((BYTE *)process + process->next))
    {
        /* the threads follow the fixed part of the process entry */
        struct thread_info *threads = (void *)((BYTE *)process + (sizeof(void *) == 8 ? 0x100 : 0xb8));
        if ((ULONG_PTR)process->process == GetCurrentProcessId())
            for (i = 0; i < process->threads; ++i)
                if ((ULONG_PTR)threads[i].thread == id)
                {
                    *state = threads[i].state;
                    *switches = threads[i].switches;
                    return TRUE;
                }
        if (!process->next) return FALSE;
    }
}

/* Wine creates the handle of a wait in the request that also queues it. In Windows the thread is
 * taken as waiting when it stays in a wait and does not run in between. That does not say what it waits
 * for, so there it only supports the result, together with the control and the order of the calls. */
static BOOL is_waiting(HANDLE thread, UINT_PTR handles)
{
    ULONG state, switches = 0, last = ~0u;
    int i, quiet = 0;
    for (i = 0; i < 2000; ++i)
    {
        Sleep(1);
        if (is_wine)
        {
            if (count_handles() > handles) return TRUE;
            continue;
        }
        if (!thread_state(GetThreadId(thread), &state, &switches)) return FALSE;
        quiet = state == WAITING && switches == last ? quiet + 1 : 0;
        last = switches;
        if (quiet == 5) return TRUE;
    }
    return FALSE;
}

static DWORD WINAPI event_thread(void *arg)
{
    (void)arg;
    return WaitForSingleObject(never, 30000);
}

/* Each round counts under one name only. A round proves something only as "kept" or "overtaken". */
enum { KEPT, UNCONFIRMED, OVERTAKEN, ERROR_NEWCOMER, ERROR_THREAD, LOST, BAD, RESULTS };
static const char *const names[] = { "kept", "unconfirmed", "overtaken", "error_newcomer", "error_thread", "lost", "bad" };

static int run(kmt_handle h1, kmt_handle h2, kmt_handle h3, BOOL suspend, LONG *detail)
{
    struct waiter w = {0};
    UINT_PTR handles;
    BOOL confirmed;
    LONG newcomer, released;
    DWORD count;
    int result = KEPT;

    w.local = h2;
    w.timeout = 3000;
    w.status = -1;
    /* suspended, so that its own handles are counted before */
    if (!(w.thread = CreateThread(NULL, 0, wait_thread, &w, CREATE_SUSPENDED, NULL))) return ERROR_THREAD;
    handles = is_wine ? count_handles() : 0;
    if ((count = ResumeThread(w.thread)) != 1) { *detail = count; return ERROR_THREAD; }
    confirmed = is_waiting(w.thread, handles);
    if (confirmed && suspend && (count = SuspendThread(w.thread))) { *detail = count; return ERROR_THREAD; }
    if ((released = kmt_release(h1, 0))) { *detail = released; result = BAD; }
    /* Without a waiter that is known to wait, the newcomer would prove nothing. */
    if (confirmed && !result)
    {
        newcomer = kmt_acquire(h3, 0, 0);
        if (!newcomer)
        {
            result = OVERTAKEN;
            if ((released = kmt_release(h3, 0))) { *detail = released; result = BAD; }
        }
        else if (newcomer != WAIT_TIMEOUT) { *detail = newcomer; result = ERROR_NEWCOMER; }
    }
    if (confirmed && suspend && (count = ResumeThread(w.thread)) != 1) { *detail = count; return ERROR_THREAD; }
    if (WaitForSingleObject(w.thread, 15000)) return ERROR_THREAD;
    CloseHandle(w.thread);
    if (result) return result;
    if (w.status) { *detail = w.status; return LOST; }
    if ((released = kmt_release(h2, 0)) || (released = kmt_acquire(h1, 0, 500))) { *detail = released; return BAD; }
    return confirmed ? KEPT : UNCONFIRMED;
}

int main(void)
{
    int suspend, round, i;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    is_wine = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") != NULL;
    { union { FARPROC proc; void *ptr; } u;
      u.proc = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
      memcpy(&p_query, &u.ptr, sizeof(p_query)); }
    never = CreateEventW(NULL, TRUE, FALSE, NULL);
    printf("method=%s\n", is_wine ? "handle" : "thread_state");

    if (!is_wine) /* does the method see a thread that is known to wait? */
    {
        HANDLE thread = CreateThread(NULL, 0, event_thread, NULL, 0, NULL);
        printf("control=%d\n", is_waiting(thread, 0));
        SetEvent(never);
        WaitForSingleObject(thread, 5000);
        CloseHandle(thread);
    }

    for (suspend = 0; suspend < 2; ++suspend)
    {
        int counts[RESULTS] = {0}, result = KEPT;
        LONG detail = 0;
        kmt_handle h1, h2, h3, global;
        if (!(h1 = kmt_create(&global)) || kmt_acquire(h1, 0, 500) || !(h2 = kmt_open(global)) ||
            !(h3 = kmt_open(global))) return 3;
        /* An unconfirmed round leaves everything as it was. After any other result the rest would only repeat it. */
        for (round = 0; round < ROUNDS && (result == KEPT || result == UNCONFIRMED); ++round)
            ++counts[result = run(h1, h2, h3, suspend, &detail)];
        printf("case=%s rounds=%d", suspend ? "suspended" : "running", round);
        for (i = 0; i < RESULTS; ++i) printf(" %s=%d", names[i], counts[i]);
        printf(" detail=%#lx\n", (unsigned long)detail);
        /* a thread may still be suspended or use the handles */
        if (result == ERROR_THREAD) return 4;
        kmt_destroy(h3);
        kmt_destroy(h2);
        kmt_destroy(h1);
    }
    printf("done\n");
    return 0;
}
