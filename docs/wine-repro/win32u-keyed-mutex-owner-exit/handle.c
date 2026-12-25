/* Does a D3DKMT keyed mutex belong to a thread or to the local handle?
 * Public gdi32 exports only. No adapter, device or window is needed.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

#define DATA  0x11223344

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

struct result { LONG status; UINT64 fence; UINT data, size; DWORD ms; };

static struct result acquire(kmt_handle local, UINT64 key, DWORD timeout_ms)
{
    struct result res = {0, 0, 0xcccccccc, 0, 0};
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
    res.size = args.size;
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

/* One worker thread runs calls on request, so that it can stay alive as the owner. */
enum op { ACQUIRE, RELEASE, DESTROY, QUIT };
struct worker { HANDLE thread, go, done; enum op op; kmt_handle local; UINT64 key; DWORD timeout; struct result res; };

static LONG destroy(kmt_handle local)
{
    struct destroy args = {local};
    return p_destroy(&args);
}

static struct result call(enum op op, kmt_handle local, UINT64 key, DWORD timeout)
{
    struct result res = {0, 0, 0, 0, 0};
    if (op == ACQUIRE) return acquire(local, key, timeout);
    if (op == RELEASE) res.status = release(local, key, 7, DATA + 1);
    if (op == DESTROY) res.status = destroy(local);
    return res;
}

static DWORD WINAPI work(void *arg)
{
    struct worker *w = arg;
    for (;;)
    {
        WaitForSingleObject(w->go, INFINITE);
        if (w->op == QUIT) return 0;
        w->res = call(w->op, w->local, w->key, w->timeout);
        SetEvent(w->done);
    }
}

static void start(struct worker *w)
{
    w->go = CreateEventW(NULL, FALSE, FALSE, NULL);
    w->done = CreateEventW(NULL, FALSE, FALSE, NULL);
    w->thread = CreateThread(NULL, 0, work, w, 0, NULL);
}

static void post(struct worker *w, enum op op, kmt_handle local, UINT64 key, DWORD timeout)
{
    w->op = op; w->local = local; w->key = key; w->timeout = timeout;
    SetEvent(w->go);
}

static struct result finish(struct worker *w)
{
    static const struct result none = {-1, 0, 0, 0, 0};
    return WaitForSingleObject(w->done, 8000) == WAIT_OBJECT_0 ? w->res : none;
}

static struct result on(struct worker *w, enum op op, kmt_handle local, UINT64 key, DWORD timeout)
{
    post(w, op, local, key, timeout);
    return finish(w);
}

static void quit(struct worker *w)
{
    w->op = QUIT;
    SetEvent(w->go);
    WaitForSingleObject(w->thread, 5000);
}

static void show(const char *what, struct result res, enum op op)
{
    printf(" %s=0x%08lx", what, res.status);
    if (op == ACQUIRE) printf("/%lx/%08x/%u/%s", (ULONG)res.fence, res.data, res.size, res.ms < 200 ? "prompt" : "waited");
}

/* a holds through h1, b is a second live thread, h2 is a second handle of this process. */
static int run(int number, const char *name)
{
    struct worker a = {0}, b = {0}, c = {0};
    kmt_handle h1, h2, h3, global;
    struct result res;
    BOOL quit_a = FALSE;

    printf("case=%s", name);
    if (create(&h1, &global) || open_global(global, &h2)) { printf(" setup=objects\n"); return 1; }
    start(&a); start(&b);
    res = on(&a, ACQUIRE, h1, 0, 500);
    if (res.status) { printf(" setup=0x%08lx\n", res.status); return 1; }
    switch (number)
    {
    case 0: show("acquire", on(&a, ACQUIRE, h1, 0, 500), ACQUIRE); break;
    case 1: show("acquire", on(&b, ACQUIRE, h1, 0, 500), ACQUIRE); break;
    case 2: show("acquire", on(&a, ACQUIRE, h2, 0, 500), ACQUIRE); break;
    case 3: show("acquire", on(&a, ACQUIRE, h1, 5, 500), ACQUIRE); break;
    case 4: show("release", on(&a, RELEASE, h2, 0, 0), RELEASE); break;
    case 5: show("release", on(&b, RELEASE, h1, 0, 0), RELEASE); break;
    case 6: quit(&a); quit_a = TRUE; show("release", on(&b, RELEASE, h1, 0, 0), RELEASE); break;
    case 7: case 8: case 9: case 10:
        /* b waits through h2, with key 5 in the last case. The main thread destroys. */
        if (number == 8) { quit(&a); quit_a = TRUE; }
        post(&b, ACQUIRE, h2, number == 10 ? 5 : 0, 3000);
        Sleep(400);
        if (number == 9) show("destroy", on(&a, DESTROY, h1, 0, 0), DESTROY);
        else show("destroy", call(DESTROY, h1, 0, 0), DESTROY);
        res = finish(&b);
        res.ms = res.ms < 2500 ? 0 : res.ms;
        show("pending", res, ACQUIRE);
        h1 = 0;
        break;
    case 11: /* a handle that does not hold it goes away */
        show("destroy", call(DESTROY, h2, 0, 0), DESTROY);
        open_global(global, &h2);
        break;
    case 12: /* released, then the last holder's handle goes away */
        show("release", on(&a, RELEASE, h1, 0, 0), RELEASE);
        show("destroy", call(DESTROY, h1, 0, 0), DESTROY);
        h1 = 0;
        break;
    case 13: /* two threads wait for the same key through two handles */
        start(&c);
        open_global(global, &h3);
        post(&b, ACQUIRE, h2, 0, 3000);
        post(&c, ACQUIRE, h3, 0, 3000);
        Sleep(400);
        show("destroy", call(DESTROY, h1, 0, 0), DESTROY);
        res = finish(&b);
        res.ms = res.ms < 2500 ? 0 : res.ms;
        show("pending", res, ACQUIRE);
        res = finish(&c);
        res.ms = res.ms < 2500 ? 0 : res.ms;
        show("pending", res, ACQUIRE);
        quit(&c);
        destroy(h3);
        h1 = 0;
        break;
    }
    /* The state left behind, seen through h2 and a new handle. */
    show("then", on(&b, ACQUIRE, h2, 0, 500), ACQUIRE);
    if ((res.status = open_global(global, &h3))) printf(" open=0x%08lx", res.status);
    else
    {
        show("fresh", on(&b, ACQUIRE, h3, 0, 500), ACQUIRE);
        destroy(h3);
    }
    if (h1) show("owner_release", call(RELEASE, h1, 0, 0), RELEASE);
    printf("\n");
    if (!quit_a) quit(&a);
    quit(&b);
    if (h1) destroy(h1);
    destroy(h2);
    return 0;
}

int main(void)
{
    static const char *const names[] =
    {
        "again_same_thread", "again_other_thread", "other_handle_same_thread", "again_other_key",
        "release_other_handle", "release_other_thread", "release_after_owner_thread",
        "destroy_from_main", "destroy_after_owner_thread", "destroy_from_owner", "destroy_wait_other_key",
        "destroy_non_owner", "destroy_after_release", "destroy_two_waiters",
    };
    int i, failed = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!load()) return 2;
    for (i = 0; i < (int)(sizeof(names) / sizeof(names[0])); ++i) failed += run(i, names[i]);
    printf("measurement=%s\n", failed ? "INCOMPLETE" : "COMPLETE");
    return failed ? 1 : 0;
}
