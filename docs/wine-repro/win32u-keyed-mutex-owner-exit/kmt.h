/* Public D3DKMT keyed mutex calls of gdi32 for the programs in this folder.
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

static inline BOOL load(void)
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

static inline LONG kmt_acquire(kmt_handle local, UINT64 key, DWORD timeout_ms)
{
    LARGE_INTEGER timeout;
    UINT data = 0;
    struct acquire2 args = {0};
    timeout.QuadPart = timeout_ms * (LONGLONG)-10000;
    args.local = local;
    args.key = key;
    args.timeout = &timeout;
    args.data = &data;
    args.size = sizeof(data);
    return p_acquire(&args);
}

static inline LONG kmt_release(kmt_handle local, UINT64 key)
{
    struct release2 args = {0};
    UINT data = 1;
    args.local = local;
    args.key = key;
    args.fence = 7;
    args.data = &data;
    args.size = sizeof(data);
    return p_release(&args);
}

static inline kmt_handle kmt_open(kmt_handle global)
{
    struct open2 args = {0};
    UINT data = 0;
    args.global = global;
    args.data = &data;
    args.size = sizeof(data);
    return p_open(&args) ? 0 : args.local;
}

static inline kmt_handle kmt_create(kmt_handle *global)
{
    struct create2 args = {0};
    UINT data = 0;
    args.data = &data;
    args.size = sizeof(data);
    if (p_create(&args)) return 0;
    *global = args.global;
    return args.local;
}

static inline LONG kmt_destroy(kmt_handle local)
{
    struct destroy args = {local};
    return p_destroy(&args);
}

struct waiter { HANDLE thread; kmt_handle local; UINT64 key; DWORD timeout, ms; volatile LONG status; };

static DWORD WINAPI wait_thread(void *arg)
{
    struct waiter *w = arg;
    DWORD start = GetTickCount();
    LONG status = kmt_acquire(w->local, w->key, w->timeout);
    w->ms = GetTickCount() - start;
    w->status = status;
    return 0;
}

static inline void wait_start(struct waiter *w, kmt_handle local, UINT64 key, DWORD timeout)
{
    w->local = local;
    w->key = key;
    w->timeout = timeout;
    w->ms = 0;
    w->status = -1;
    w->thread = CreateThread(NULL, 0, wait_thread, w, 0, NULL);
}

static inline BOOL wait_pending(struct waiter *w, DWORD ms)
{
    return WaitForSingleObject(w->thread, ms) == WAIT_TIMEOUT;
}
