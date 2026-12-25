/* What happens to a D3DKMT keyed mutex when its owner exits without releasing it.
 * Public gdi32 exports only. No adapter, device or window is needed.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef UINT kmt_handle;
struct create2  { UINT64 key; kmt_handle global, local; void *data; UINT size, flags; };
struct open2    { kmt_handle global, local; void *data; UINT size; };
struct destroy  { kmt_handle local; };
struct acquire2 { kmt_handle local; UINT64 key; LARGE_INTEGER *timeout; UINT64 fence; void *data; UINT size; };
struct release2 { kmt_handle local; UINT64 key; UINT64 fence; void *data; UINT size; };

static LONG (WINAPI *p_create)(struct create2 *);
static LONG (WINAPI *p_open)(struct open2 *);
static LONG (WINAPI *p_destroy)(const struct destroy *);
static LONG (WINAPI *p_acquire)(struct acquire2 *);
static LONG (WINAPI *p_release)(struct release2 *);

#define FENCE 7
#define DATA  0x11223344
#define WAIT_MS 3000

static BOOL load(void)
{
    HMODULE gdi = LoadLibraryW(L"gdi32.dll");
    union { FARPROC proc; void *ptr; } u;
#define GET(var, name) u.proc = GetProcAddress(gdi, name); memcpy(&var, &u.ptr, sizeof(var)); \
    if (!var) { printf("missing=%s\n", name); return FALSE; }
    GET(p_create, "D3DKMTCreateKeyedMutex2")
    GET(p_open, "D3DKMTOpenKeyedMutex2")
    GET(p_destroy, "D3DKMTDestroyKeyedMutex")
    GET(p_acquire, "D3DKMTAcquireKeyedMutex2")
    GET(p_release, "D3DKMTReleaseKeyedMutex2")
#undef GET
    return TRUE;
}

struct result { LONG status; UINT64 fence; UINT data; DWORD ms; };

static struct result acquire(kmt_handle local, UINT64 key, DWORD timeout_ms)
{
    struct result res = {0, 0, 0xcccccccc, 0};
    LARGE_INTEGER timeout;
    struct acquire2 args = {0};
    DWORD start = GetTickCount();
    timeout.QuadPart = timeout_ms * (LONGLONG)-10000;
    args.local = local;
    args.key = key;
    args.timeout = &timeout;
    args.fence = 0xdeadbeef;
    args.data = &res.data;
    args.size = sizeof(res.data);
    res.status = p_acquire(&args);
    res.fence = args.fence;
    res.ms = GetTickCount() - start;
    return res;
}

static LONG release(kmt_handle local, UINT64 key, UINT64 fence, UINT data)
{
    struct release2 args = {0};
    args.local = local;
    args.key = key;
    args.fence = fence;
    args.data = &data;
    args.size = sizeof(data);
    return p_release(&args);
}

static LONG open_global(kmt_handle global, kmt_handle *local)
{
    struct open2 args = {0};
    UINT data = 0;
    LONG status;
    args.global = global;
    args.data = &data;
    args.size = sizeof(data);
    status = p_open(&args);
    *local = args.local;
    return status;
}

static LONG create(kmt_handle *local, kmt_handle *global)
{
    struct create2 args = {0};
    UINT data = DATA;
    LONG status;
    args.data = &data;
    args.size = sizeof(data);
    status = p_create(&args);
    *local = args.local;
    *global = args.global;
    return status;
}

enum how { RELEASE, THREAD_RETURN, THREAD_KILL, PROCESS_EXIT, PROCESS_KILL, HOWS };
static const char *const names[] = {"release", "thread_return", "thread_kill", "process_exit", "process_kill"};

/* Shared with the owner process through an inherited mapping. */
struct shared { volatile kmt_handle global; volatile LONG status; volatile LONG held; };

struct owner { enum how how; kmt_handle global; BOOL creator; struct shared *shared; HANDLE held, go; };

static DWORD WINAPI own(void *arg)
{
    struct owner *o = arg;
    struct result res;
    kmt_handle local = 0, global = o->global;
    LONG status = o->creator ? create(&local, &global) : open_global(global, &local);

    /* Publish a known fence and data once, then take the lock again. */
    if (!status) { res = acquire(local, 0, 1000); status = res.status; }
    if (!status) status = release(local, 0, FENCE, DATA + 1);
    if (!status) { res = acquire(local, 0, 1000); status = res.status; }
    o->shared->global = global;
    o->shared->status = status;
    o->shared->held = !status;
    SetEvent(o->held);
    if (status) return 1;
    if (WaitForSingleObject(o->go, 15000) != WAIT_OBJECT_0) return 2;
    switch (o->how)
    {
    case RELEASE: o->shared->status = release(local, 0, FENCE + 1, DATA + 2); Sleep(300); return 0;
    case THREAD_RETURN: return 0;
    case THREAD_KILL: Sleep(INFINITE); return 0;
    case PROCESS_EXIT: ExitProcess(0);
    default: TerminateProcess(GetCurrentProcess(), 0);
    }
    return 0;
}

struct waiter { kmt_handle local; HANDLE started; struct result res; };

static DWORD WINAPI wait_for(void *arg)
{
    struct waiter *w = arg;
    SetEvent(w->started);
    w->res = acquire(w->local, 0, WAIT_MS);
    return 0;
}

static int run(enum how how, BOOL creator, BOOL pending)
{
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE, 0, sizeof(struct shared), NULL);
    struct shared *shared = MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, 0);
    HANDLE held = CreateEventW(&sa, TRUE, FALSE, NULL), go = CreateEventW(&sa, TRUE, FALSE, NULL);
    HANDLE end = NULL, thread = NULL;
    struct waiter w = {0};
    struct owner o;
    struct result again;
    struct destroy d;
    kmt_handle local = 0, global = 0;
    LONG status, released;
    DWORD ret;

    printf("case=%s creator=%s wait=%s ", names[how], creator ? "owner" : "survivor", pending ? "before" : "after");
    if (!shared || !held || !go) { printf("setup=objects\n"); return 1; }
    if (!creator && (status = create(&local, &global))) { printf("create=0x%08lx\n", status); return 1; }
    o.how = how; o.global = global; o.creator = creator; o.shared = shared; o.held = held; o.go = go;
    if (how == THREAD_RETURN || how == THREAD_KILL) end = CreateThread(NULL, 0, own, &o, 0, NULL);
    else
    {
        STARTUPINFOW si = {0};
        PROCESS_INFORMATION pi;
        WCHAR path[MAX_PATH], cmd[256];
        si.cb = sizeof(si);
        GetModuleFileNameW(NULL, path, MAX_PATH);
        swprintf(cmd, 256, L"owner %d %x %d %lx %lx %lx", how, global, creator, (ULONG)(ULONG_PTR)mapping,
                 (ULONG)(ULONG_PTR)held, (ULONG)(ULONG_PTR)go);
        if (CreateProcessW(path, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi))
        {
            CloseHandle(pi.hThread);
            end = pi.hProcess;
        }
    }
    if (!end || WaitForSingleObject(held, 10000) != WAIT_OBJECT_0 || !shared->held)
    {
        printf("setup=owner status=0x%08lx\n", shared->status);
        return 1;
    }
    /* A second reference must exist before the creator goes away. */
    if (creator && (status = open_global(shared->global, &local))) { printf("open=0x%08lx\n", status); return 1; }
    w.local = local;
    w.started = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (pending)
    {
        thread = CreateThread(NULL, 0, wait_for, &w, 0, NULL);
        WaitForSingleObject(w.started, 1000);
        if (WaitForSingleObject(thread, 300) != WAIT_TIMEOUT)
        {
            printf("setup=not_blocked status=0x%08lx\n", w.res.status);
            return 1;
        }
    }
    SetEvent(go);
    if (how == THREAD_KILL) { Sleep(100); TerminateThread(end, 0); }
    ret = WaitForSingleObject(end, 5000);
    if (ret != WAIT_OBJECT_0) { printf("setup=owner_alive\n"); return 1; }
    if (pending) WaitForSingleObject(thread, WAIT_MS + 2000);
    else wait_for(&w);
    /* Then the state left behind, from this thread. */
    released = pending ? -1 : release(local, 0, FENCE + 2, DATA + 3);
    again = acquire(local, 0, 300);
    printf("status=0x%08lx fence=%lu data=%08x %s", w.res.status, (ULONG)w.res.fence, w.res.data,
           w.res.ms < WAIT_MS - 500 ? "prompt" : "timed_out");
    if (!pending) printf(" release=0x%08lx", released);
    printf(" again=0x%08lx fence=%lu data=%08x\n", again.status, (ULONG)again.fence, again.data);
    if (thread) CloseHandle(thread);
    d.local = local;
    if ((status = p_destroy(&d))) printf("destroy=0x%08lx\n", status);
    CloseHandle(w.started); CloseHandle(end); CloseHandle(held); CloseHandle(go);
    UnmapViewOfFile(shared); CloseHandle(mapping);
    return 0;
}

static DWORD WINAPI watchdog(void *arg)
{
    (void)arg;
    Sleep(100000);
    printf("watchdog=1\n");
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), 99);
    return 0;
}

int main(void)
{
    int argc, failed = 0;
    WCHAR **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    int how, creator, pending;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    CloseHandle(CreateThread(NULL, 0, watchdog, NULL, 0, NULL));
    if (argc == 7 && !wcscmp(argv[0], L"owner"))
    {
        struct owner o;
        o.how = _wtoi(argv[1]);
        o.global = wcstoul(argv[2], NULL, 16);
        o.creator = _wtoi(argv[3]);
        o.shared = MapViewOfFile((HANDLE)(ULONG_PTR)wcstoul(argv[4], NULL, 16), FILE_MAP_WRITE, 0, 0, 0);
        o.held = (HANDLE)(ULONG_PTR)wcstoul(argv[5], NULL, 16);
        o.go = (HANDLE)(ULONG_PTR)wcstoul(argv[6], NULL, 16);
        return o.shared ? own(&o) : 3;
    }
    for (how = 0; how < HOWS; ++how)
        for (creator = 0; creator < 2; ++creator)
            for (pending = 1; pending >= 0; --pending)
                failed += run(how, creator, pending);
    printf("measurement=%s\n", failed ? "INCOMPLETE" : "COMPLETE");
    return failed ? 1 : 0;
}
