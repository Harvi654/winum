/* Do new objects work when they get the handle values of a killed waiter?
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include "kmt.h"

#define ROUNDS 8
#define EVENTS 64
#define MAX_VALUE 0x4000

static kmt_handle h1, h2, global;

static BOOL valid(HANDLE handle)
{
    DWORD flags;
    return GetHandleInformation(handle, &flags);
}

/* Count the events that do not behave like new ones, and close them. */
static int check_events(HANDLE *events, int count)
{
    int i, bad = 0;
    for (i = 0; i < count; ++i)
    {
        BOOL ok = WaitForSingleObject(events[i], 0) == WAIT_TIMEOUT;
        ok = SetEvent(events[i]) && ok;
        ok = WaitForSingleObject(events[i], 1000) == WAIT_OBJECT_0 && ok;
        ok = ResetEvent(events[i]) && ok;
        ok = WaitForSingleObject(events[i], 0) == WAIT_TIMEOUT && ok;
        ok = CloseHandle(events[i]) && ok;
        if (!ok) ++bad;
    }
    return bad;
}

static BOOL setup(void)
{
    return (h1 = kmt_create(&global)) && !kmt_acquire(h1, 0, 500) && (h2 = kmt_open(global));
}

/* what: 0 the wait times out, 1 it is killed, 2 it is killed after it got the mutex */
static int reuse(int what)
{
    HANDLE events[EVENTS];
    int i, round, bad = 0, setup_bad = 0;

    if (!setup()) return 3;
    for (round = 0; round < ROUNDS; ++round)
    {
        struct waiter w;
        wait_start(&w, h2, 0, what ? 30000 : 100);
        if (what && !wait_pending(&w, 150)) ++setup_bad;
        if (what == 2)
        {
            SuspendThread(w.thread);
            if (kmt_release(h1, 0)) ++setup_bad;
        }
        if (what) TerminateThread(w.thread, 0);
        if (WaitForSingleObject(w.thread, 5000)) return 4;
        for (i = 0; i < EVENTS; ++i) events[i] = CreateEventW(NULL, TRUE, FALSE, NULL);
        bad += check_events(events, EVENTS);
        CloseHandle(w.thread);
        if (what == 2 && (kmt_release(h2, 0) || kmt_acquire(h1, 0, 500))) ++setup_bad;
    }
    printf(" setup_bad=%d wrong_events=%d", setup_bad, bad);
    return 0;
}

/* The low two bits of a handle are not part of its value. */
static int alias(void)
{
    HANDLE event = CreateEventW(NULL, TRUE, FALSE, NULL);
    printf(" set=%d", SetEvent((HANDLE)((UINT_PTR)event | 1)));
    printf(" closed=%d", CloseHandle((HANDLE)((UINT_PTR)event | 1)));
    printf(" still_valid=%d", valid(event));
    return 0;
}

/* Only Wine keeps its internal handles where a program can see them. Close one through an alias,
 * as a program that closes everything it finds could do. */
static int internal(void)
{
    static BOOL before[MAX_VALUE / 4];
    HANDLE found = 0, dup = 0, event, extra[8];
    struct waiter w;
    UINT_PTR value;
    int i, count = 0;

    if (!GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version")) { printf(" not_wine"); return 0; }
    if (!setup()) return 3;
    for (value = 4; value < MAX_VALUE; value += 4) before[value / 4] = valid((HANDLE)value);
    wait_start(&w, h2, 0, 30000);
    if (!wait_pending(&w, 200)) return 3;
    for (value = 4; value < MAX_VALUE; value += 4)
    {
        HANDLE handle = (HANDLE)value;
        if (before[value / 4] || !valid(handle) || handle == w.thread) continue;
        /* the wait is the new handle that is neither a thread nor signaled */
        if (GetThreadId(handle) || WaitForSingleObject(handle, 0) != WAIT_TIMEOUT) continue;
        found = handle;
        ++count;
    }
    printf(" candidates=%d", count);
    if (count != 1) return 3;
    if (!DuplicateHandle(GetCurrentProcess(), found, GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS)) return 3;
    printf(" closed=%d", CloseHandle((HANDLE)((UINT_PTR)found | 1)));
    for (i = 0, event = 0; i < 8; ++i)
        if ((extra[i] = CreateEventW(NULL, TRUE, FALSE, NULL)) == found) event = found;
    printf(" reused=%d", event != 0);
    TerminateThread(w.thread, 0);
    WaitForSingleObject(w.thread, 5000);
    printf(" event_valid=%d", valid(event));
    printf(" wrong_events=%d", check_events(extra, 8));
    CloseHandle(dup);
    return 0;
}

static const char *const names[] = { "timed_out", "killed_pending", "killed_granted", "alias", "wait_closed_by_alias" };

int main(int argc, char **argv)
{
    int i, ret, failed = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    for (i = 0; i < 5; ++i)
    {
        if (argc > 1 && strcmp(argv[1], names[i])) continue;
        printf("case=%s", names[i]);
        ret = i < 3 ? reuse(i) : i == 3 ? alias() : internal();
        printf(" result=%d\n", ret);
        failed |= ret;
    }
    printf("done\n");
    return failed;
}
