/* Two threads wait on the CPU for the same value of one fence. It is signaled once. Do both return? (R28)
 * Public D3DKMT calls only. Windows needs a display driver with monitored fences, else it says so.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef UINT kmt_handle;
struct open_adapter { WCHAR name[32]; kmt_handle adapter; LUID luid; UINT source; };
struct create_device { union { kmt_handle adapter; void *ptr; } u; UINT flags; kmt_handle device; void *buffer; UINT size;
                       void *allocations; UINT allocation_count; void *patches; UINT patch_count; };
struct sync_info { UINT type, flags; union { UINT64 initial; UINT64 reserved[8]; } u; kmt_handle shared; };
struct create_sync { kmt_handle device; struct sync_info info; kmt_handle sync; };
struct wait_cpu { kmt_handle device; UINT count; const kmt_handle *syncs; const UINT64 *values; HANDLE event; UINT flags; };
struct signal_cpu { kmt_handle device; UINT count; const kmt_handle *syncs; const UINT64 *values; UINT flags; };

static LONG (WINAPI *p_open_adapter)(struct open_adapter *);
static LONG (WINAPI *p_create_device)(struct create_device *);
static LONG (WINAPI *p_create_sync)(struct create_sync *);
static LONG (WINAPI *p_wait)(const struct wait_cpu *);
static LONG (WINAPI *p_signal)(const struct signal_cpu *);
static kmt_handle device, sync;

struct waiter { UINT64 value; HANDLE started; LONG status; };

static DWORD WINAPI wait_thread(void *arg)
{
    struct waiter *w = arg;
    struct wait_cpu wait = {device, 1, &sync, &w->value, NULL, 0};
    SetEvent(w->started);
    w->status = p_wait(&wait);
    return 0;
}

static LONG signal_value(UINT64 value)
{
    struct signal_cpu args = {device, 1, &sync, &value, 0};
    return p_signal(&args);
}

int main(void)
{
    static const struct { const char *name; unsigned count, step; } cases[] =
        {{"one", 1, 0}, {"different", 2, 1}, {"same", 2, 0}, {"same4", 4, 0}};
    struct open_adapter adapter = {L"\\\\.\\DISPLAY1", 0, {0, 0}, 0};
    struct create_device create = {{0}, 0, 0, NULL, 0, NULL, 0, NULL, 0};
    struct create_sync args;
    HMODULE gdi = LoadLibraryW(L"gdi32.dll");
    union { FARPROC proc; void *ptr; } u;
    UINT64 value = 1;
    unsigned c, round, i;
    LONG status;

    setvbuf(stdout, NULL, _IONBF, 0);
#define GET(var, name) u.proc = GetProcAddress(gdi, name); memcpy(&var, &u.ptr, sizeof(var)); \
    if (!var) { printf("missing=%s\n", name); return 2; }
    GET(p_open_adapter, "D3DKMTOpenAdapterFromGdiDisplayName")
    GET(p_create_device, "D3DKMTCreateDevice")
    GET(p_create_sync, "D3DKMTCreateSynchronizationObject2")
    GET(p_wait, "D3DKMTWaitForSynchronizationObjectFromCpu")
    GET(p_signal, "D3DKMTSignalSynchronizationObjectFromCpu")
#undef GET
    if ((status = p_open_adapter(&adapter))) { printf("adapter=%08lx\n", (unsigned long)status); return 3; }
    create.u.adapter = adapter.adapter;
    if ((status = p_create_device(&create))) { printf("device=%08lx\n", (unsigned long)status); return 3; }
    device = create.device;
    memset(&args, 0, sizeof(args));
    args.device = device;
    args.info.type = 5;  /* monitored fence */
    args.info.flags = 3; /* shared by NT handles. Unpatched Wine only waits for shared ones. */
    if ((status = p_create_sync(&args)))
    {
        printf("shared_fence=%08lx\n", (unsigned long)status);
        memset(&args.info, 0, sizeof(args.info));
        args.info.type = 5;
        if ((status = p_create_sync(&args))) { printf("fence=%08lx\n", (unsigned long)status); return 3; }
    }
    sync = args.sync;

    for (c = 0; c < ARRAYSIZE(cases); ++c)
    {
        unsigned returned = 0, stuck = 0, after_next = 0, failed = 0, early = 0;
        for (round = 0; round < 50; ++round)
        {
            struct waiter w[4];
            HANDLE threads[4];
            DWORD ret;
            for (i = 0; i < cases[c].count; ++i)
            {
                w[i].value = value + 1 + i * cases[c].step;
                w[i].status = -1;
                w[i].started = CreateEventW(NULL, TRUE, FALSE, NULL);
                threads[i] = CreateThread(NULL, 0, wait_thread, &w[i], 0, NULL);
                WaitForSingleObject(w[i].started, 5000);
            }
            Sleep(10);
            for (i = 0; i < cases[c].count; ++i) early += WaitForSingleObject(threads[i], 0) == WAIT_OBJECT_0;
            value += 1 + (cases[c].count - 1) * cases[c].step;
            if ((status = signal_value(value))) { printf("signal=%08lx\n", (unsigned long)status); return 4; }
            ret = WaitForMultipleObjects(cases[c].count, threads, TRUE, 200);
            for (i = 0; i < cases[c].count; ++i)
            {
                if (WaitForSingleObject(threads[i], 0) == WAIT_OBJECT_0) ++returned;
                else ++stuck;
            }
            /* Later values reach the ones that were left behind, one each. */
            for (i = 0; ret == WAIT_TIMEOUT && i < 8; ++i)
            {
                signal_value(++value);
                ret = WaitForMultipleObjects(cases[c].count, threads, TRUE, 100);
                if (ret != WAIT_TIMEOUT) after_next++;
            }
            if (ret == WAIT_TIMEOUT) { printf("case=%s never returned\n", cases[c].name); return 5; }
            for (i = 0; i < cases[c].count; ++i)
            {
                failed += w[i].status != 0;
                CloseHandle(threads[i]);
                CloseHandle(w[i].started);
            }
        }
        printf("case=%s rounds=%u waiters=%u returned=%u stuck=%u freed_by_later_signal=%u early=%u failed=%u\n",
               cases[c].name, round, cases[c].count, returned, stuck, after_next, early, failed);
    }
    return 0;
}
