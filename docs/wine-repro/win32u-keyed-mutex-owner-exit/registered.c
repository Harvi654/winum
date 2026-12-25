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
 * taken as waiting when it stays in a wait and does not run in between. */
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

int main(void)
{
    int suspend, round;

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
        int unconfirmed = 0, overtaken = 0, lost = 0, bad = 0;
        kmt_handle h1, h2, h3, global;
        if (!(h1 = kmt_create(&global)) || kmt_acquire(h1, 0, 500) || !(h2 = kmt_open(global)) ||
            !(h3 = kmt_open(global))) return 3;
        for (round = 0; round < ROUNDS; ++round)
        {
            struct waiter w = {0};
            UINT_PTR handles;
            LONG newcomer;
            w.local = h2;
            w.timeout = 3000;
            w.status = -1;
            /* suspended, so that its own handles are counted before */
            w.thread = CreateThread(NULL, 0, wait_thread, &w, CREATE_SUSPENDED, NULL);
            handles = is_wine ? count_handles() : 0;
            ResumeThread(w.thread);
            if (!is_waiting(w.thread, handles)) ++unconfirmed;
            if (suspend) SuspendThread(w.thread);
            if (kmt_release(h1, 0)) ++bad;
            if ((newcomer = kmt_acquire(h3, 0, 0)) != WAIT_TIMEOUT)
            {
                ++overtaken;
                kmt_release(h3, 0);
            }
            if (suspend) ResumeThread(w.thread);
            if (WaitForSingleObject(w.thread, 15000)) return 4;
            if (w.status) ++lost;
            CloseHandle(w.thread);
            if (kmt_release(h2, 0) || kmt_acquire(h1, 0, 500)) ++bad;
            /* the rest would only repeat it */
            if (unconfirmed || overtaken || lost || bad) { ++round; break; }
        }
        printf("case=%s rounds=%d unconfirmed=%d overtaken=%d lost=%d bad=%d\n",
               suspend ? "suspended" : "running", round, unconfirmed, overtaken, lost, bad);
        kmt_destroy(h3);
        kmt_destroy(h2);
        kmt_destroy(h1);
    }
    printf("done\n");
    return 0;
}
