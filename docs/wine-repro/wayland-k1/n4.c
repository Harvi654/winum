/* AI-assisted (Codex), LGPL-2.1-or-later. Reuse the K1 GL and IPC controls. */
#define main k1_original_main
#include "k1.c"
#undef main

static void mark(const char *event)
{
    char line[64];
    DWORD size, written;
    /* A CRT fprintf may split a marker across concurrent Wine trace lines. */
    size = snprintf(line, sizeof(line), "K1N4 %s\n", event);
    if (size >= sizeof(line) || !WriteFile(GetStdHandle(STD_ERROR_HANDLE), line, size, &written, NULL)
        || written != size) ExitProcess(30);
}

/* exit-slow only. ExitProcess ends the other threads first, then runs this, and only
 * after it the process counts as ended. A library with a slow detach does the same. */
static void NTAPI detach(void *unused)
{
    (void)unused;
    mark("detach");
    Sleep(5000);
    mark("detached");
}

/* N4a only. Park our own A19 presenter between messages, outside GL. */
static HWND presenter;
static HANDLE parked, release_presenter, host_process, presenter_thread;
static HHOOK hook;
#define PARK_MESSAGE (WM_APP + 90)

static LRESULT CALLBACK park_message(int code, WPARAM remove, LPARAM data)
{
    const MSG *msg = (const MSG *)data;
    if (code == HC_ACTION && remove == PM_REMOVE && msg->hwnd == presenter && msg->message == PARK_MESSAGE)
    {
        mark("parked");
        SetEvent(parked);
        mark(WaitForSingleObject(release_presenter, 15000) == WAIT_OBJECT_0 ? "unparked" : "park_timeout");
    }
    return CallNextHookEx(NULL, code, remove, data);
}

static BOOL park_presenter(HWND host)
{
    DWORD pid, tid, start;
    presenter = (HWND)GetPropW(host, L"__wine_swapchain_presenter");
    if (!presenter) { mark("no_presenter"); return FALSE; }
    tid = GetWindowThreadProcessId(presenter, &pid);
    if (!tid || pid != GetCurrentProcessId() || tid == GetCurrentThreadId()) return FALSE;
    parked = CreateEventW(NULL, TRUE, FALSE, NULL);
    release_presenter = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!parked || !release_presenter) return FALSE;
    if (!(presenter_thread = OpenThread(THREAD_TERMINATE | SYNCHRONIZE, FALSE, tid))) return FALSE;
    hook = SetWindowsHookExW(WH_GETMESSAGE, park_message, NULL, tid);
    if (!hook || !PostMessageW(presenter, PARK_MESSAGE, 0, 0)) return FALSE;
    start = GetTickCount();
    while (WaitForSingleObject(parked, 0) != WAIT_OBJECT_0)
        if (GetTickCount() - start > 2000 || !pump(NULL, 0, 20, FALSE)) return FALSE;
    return TRUE;
}

/* H1 only. Hold the swapchain's keyed mutex the way release_image does.
 * The public opens find it in this fresh prefix: the only mutex with four
 * bytes of runtime data, followed directly by the swapchain's fence. */
struct open_mutex { UINT global, local; void *data; UINT size; };
struct open_sync { UINT global, local; UINT64 reserved[8]; };
struct acquire_mutex { UINT local; UINT64 key; LARGE_INTEGER *timeout; UINT64 fence; void *data; UINT size; };
struct release_mutex { UINT local; UINT64 key; UINT64 fence; void *data; UINT size; };
struct signal_sync { UINT device, count; const UINT *objects; const UINT64 *values; UINT flags; };
static LONG (WINAPI *p_open_mutex)(struct open_mutex *);
static LONG (WINAPI *p_open_sync)(struct open_sync *);
static LONG (WINAPI *p_acquire_mutex)(struct acquire_mutex *);
static LONG (WINAPI *p_release_mutex)(struct release_mutex *);
static LONG (WINAPI *p_signal_sync)(const struct signal_sync *);
static UINT chain_mutex, chain_sync, chain_state;
static UINT64 chain_fence;

static BOOL find_chain_lock(void)
{
    HMODULE gdi = GetModuleHandleW(L"gdi32.dll");
    unsigned i, found = 0;
    union { FARPROC proc; void *ptr; } u;
#define GET(var, name) u.proc = GetProcAddress(gdi, name); memcpy(&var, &u.ptr, sizeof(var)); if (!var) return FALSE
    GET(p_open_mutex, "D3DKMTOpenKeyedMutex2");
    GET(p_open_sync, "D3DKMTOpenSynchronizationObject");
    GET(p_acquire_mutex, "D3DKMTAcquireKeyedMutex2");
    GET(p_release_mutex, "D3DKMTReleaseKeyedMutex2");
    GET(p_signal_sync, "D3DKMTSignalSynchronizationObjectFromCpu");
#undef GET
    for (i = 0; i < 256; ++i)
    {
        UINT state = ~0u, global = 0x40000002 | (i << 6);
        struct open_mutex mutex = {global, 0, &state, sizeof(state)};
        struct open_sync sync = {global + 0x40, 0, {0}};
        if (p_open_mutex(&mutex) || state > 7) continue;
        if (p_open_sync(&sync)) return FALSE;
        chain_mutex = mutex.local;
        chain_sync = sync.local;
        found++;
    }
    return found == 1;
}

static BOOL lock_chain(void)
{
    LARGE_INTEGER timeout;
    struct acquire_mutex args = {chain_mutex, 0, &timeout, 0, &chain_state, sizeof(chain_state)};
    timeout.QuadPart = -10000000;
    if (p_acquire_mutex(&args) || chain_state) return FALSE; /* No free slot is expected. */
    chain_fence = args.fence + 1;
    return TRUE;
}

/* Hold it through the swapchain's own local handle, as if a thread of this
 * process had ended between acquire and release. Local handles are numbered. */
static BOOL lock_chain_owned(void)
{
    unsigned i;
    for (i = 0; i < 256; ++i)
    {
        UINT state = ~0u, local = 0x40000000 | (i << 6);
        LARGE_INTEGER timeout = {0};
        struct acquire_mutex args = {local, 0, &timeout, 0, &state, sizeof(state)};
        if (local != chain_mutex && !p_acquire_mutex(&args) && args.size == sizeof(state) && !state) return TRUE;
    }
    return FALSE;
}

static BOOL signal_chain(void)
{
    struct signal_sync args = {0, 1, &chain_sync, &chain_fence, 0};
    return !p_signal_sync(&args);
}

static BOOL unlock_chain(void)
{
    struct release_mutex args = {chain_mutex, 0, chain_fence, &chain_state, sizeof(chain_state)};
    return !p_release_mutex(&args);
}

static HANDLE fourth_start, owner;
static LONG in_fourth;

static ULONGLONG owner_cpu(void)
{
    FILETIME created, exited, kernel, user;
    if (!GetThreadTimes(owner, &created, &exited, &kernel, &user)) return 0;
    return (((ULONGLONG)kernel.dwHighDateTime << 32) | kernel.dwLowDateTime) +
           (((ULONGLONG)user.dwHighDateTime << 32) | user.dwLowDateTime);
}

static DWORD WINAPI check_owner(void *unused)
{
    ULONGLONG cpu = 0;
    if (WaitForSingleObject(fourth_start, 20000) != WAIT_OBJECT_0) return 0;
    for (int i = 0; i < 2; ++i)
    {
        if (WaitForSingleObject(owner, 2000) != WAIT_TIMEOUT) break;
        if (!InterlockedCompareExchange(&in_fourth, 0, 0)) break;
        if (host_process && WaitForSingleObject(host_process, 0) == WAIT_OBJECT_0)
            mark(i ? "host_gone4" : "host_gone2");
        mark(i ? "live4" : "live2");
        /* Separate a sleeping wait from a retry loop, over the last two seconds. */
        if (i) mark(owner_cpu() - cpu > 5000000 ? "cpu_busy" : "cpu_idle");
        cpu = owner_cpu();
    }
    return 0;
}

static int burst(HWND host, BOOL isolated)
{
    HWND view;
    HDC dc;
    HGLRC rc;
    MSG msg;
    unsigned i;
    role = "helper";
    if (isolated)
    {
        DWORD pid;
        if (!GetWindowThreadProcessId(host, &pid) ||
            !(host_process = OpenProcess(SYNCHRONIZE, FALSE, pid))) return 18;
    }
    view = gl_child(host, 40, 240);
    if (!view || !setup_gl(view, &dc, &rc)) return 10;
    fourth_start = CreateEventW(NULL, TRUE, FALSE, NULL);
    owner = OpenThread(SYNCHRONIZE | THREAD_QUERY_INFORMATION, FALSE, GetCurrentThreadId());
    if (!fourth_start || !owner) return 15;
    HANDLE monitor = CreateThread(NULL, 0, check_owner, NULL, 0, NULL);
    if (!monitor) return 16;
    CloseHandle(monitor);
    mark("warm");
    for (i = 0; i < 8; ++i)
    {
        if (!draw(dc, FALSE, i % 2, TRUE) || gl_errors) return 11;
        Sleep(40);
    }
    if (!PostMessageW(host, READY, 1, (LPARAM)view)) return 12;
    for (;;)
    {
        if (GetMessageW(&msg, NULL, 0, 0) <= 0) return 13;
        if (msg.hwnd == view && msg.message == STEP) break;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    for (i = 0; i < 4; ++i)
    {
        BOOL ok;
        if (i == 3)
        {
            InterlockedExchange(&in_fourth, 1);
            if (!SetEvent(fourth_start)) return 17;
        }
        mark("enter");
        ok = draw(dc, TRUE, i % 2, FALSE);
        if (i == 3) InterlockedExchange(&in_fourth, 0);
        mark(ok && !gl_errors ? "returned" : "draw_error");
        if (!ok || gl_errors) return 14;
    }
    mark("burst_done");
    /* Service pending positioning messages before this window disappears. */
    pump(NULL, 0, 500, FALSE);
    wglMakeCurrent(NULL, NULL);
    cleanup(view, dc, rc);
    mark("helper_done");
    return 0;
}

/* A third process retains the exact helper object across intentional host loss. */
static BOOL start_witness(HANDLE helper)
{
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi;
    WCHAR cmd[128];
    BOOL ok;

    si.cb = sizeof(si);
    if (!SetHandleInformation(helper, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)) return FALSE;
    swprintf(cmd, 128, L"k1.exe witness %lx", (unsigned long)(uintptr_t)helper);
    ok = CreateProcessW(L"C:\\k1.exe", cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi);
    SetHandleInformation(helper, HANDLE_FLAG_INHERIT, 0);
    if (!ok) return FALSE;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return TRUE;
}

static int witness(HANDLE helper)
{
    char event[48];
    DWORD code;
    if (WaitForSingleObject(helper, 35000) != WAIT_OBJECT_0 || !GetExitCodeProcess(helper, &code))
    {
        mark("witness_failed");
        return 32;
    }
    CloseHandle(helper);
    snprintf(event, sizeof(event), "helper_exit_%lu", (unsigned long)code);
    mark(event);
    return 0;
}

static int exercise(const char *mode)
{
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    WCHAR cmd[128];
    HWND host, pane = NULL, second = NULL;
    DWORD start;
    BOOL lock = !strncmp(mode, "lock-", 5);
    BOOL owned = !strcmp(mode, "lock-owned"), reparent = owned || !strcmp(mode, "present-reparent");
    BOOL presenter_loss = !strcmp(mode, "presenter-loss") || !strcmp(mode, "lock-presenter");
    BOOL isolated = lock || reparent || !strcmp(mode, "present-loss") || !strcmp(mode, "present-resume") ||
                    !strcmp(mode, "exit-slow") || !strcmp(mode, "presenter-loss");
    BOOL loss = !strcmp(mode, "present-loss") || !strcmp(mode, "exit-slow") || (lock && !owned && !presenter_loss && strcmp(mode, "lock-resume"));
    BOOL ok, pumped = FALSE;
    host = CreateWindowW(L"K1Host", L"K1-N4", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                         80, 80, 500, 360, NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!host) return 20;
    if (reparent)
    {
        /* A pane of the host between both windows, so that the host alone can move it. */
        second = CreateWindowW(L"K1Host", L"K1-N4 second", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                               620, 80, 500, 360, NULL, NULL, GetModuleHandleW(NULL), NULL);
        pane = CreateWindowW(L"K1Host", L"", WS_CHILD | WS_CLIPCHILDREN | WS_VISIBLE,
                             0, 0, 480, 320, host, NULL, GetModuleHandleW(NULL), NULL);
        if (!second || !pane) return 20;
    }
    si.cb = sizeof(si);
    swprintf(cmd, 128, L"order-helper.exe %ls %lx", isolated ? L"monitor" : L"child", (unsigned long)(uintptr_t)(pane ? pane : host));
    if (!CreateProcessW(L"C:\\order-helper.exe", cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) return 21;
    CloseHandle(pi.hThread);
    helper_pid = pi.dwProcessId;
    if (loss && !start_witness(pi.hProcess)) return 33;
    if (!pump(pi.hProcess, 1, 15000, FALSE) || !pump(pi.hProcess, 0, 400, FALSE)) return 22;
    if (isolated && !park_presenter(host)) { mark("park_failed"); return 28; }
    if (lock && !find_chain_lock()) { mark("no_chain_lock"); return 34; }
    mark("pause");
    if (!PostMessageW(child, STEP, 1, 0)) return 23;
    start = GetTickCount();
    /* Only N4a dispatches here. The external observer checks the trace before acting. */
    while (GetFileAttributesW(L"C:\\n4-go") == INVALID_FILE_ATTRIBUTES)
    {
        if (GetTickCount() - start > 10000) { mark("gate_timeout"); return 24; }
        if (!isolated) Sleep(20);
        else if (!pump(NULL, 0, 20, FALSE)) return 29;
        else if (!pumped && GetTickCount() - start >= 100) { mark("ui_pumped"); pumped = TRUE; }
    }
    mark("action");
    if (lock)
    {
        if (owned ? !lock_chain_owned() : !lock_chain()) { mark("lock_failed"); return 35; }
        mark("locked");
        if (strcmp(mode, "lock-before") && !owned)
        {
            mark("signal"); /* First, the producer may run before the call returns. */
            if (!signal_chain()) { mark("lock_failed"); return 35; }
            Sleep(300); /* The producer wakes and asks for the mutex. */
        }
        if (!strcmp(mode, "lock-resume"))
        {
            mark("unlock");
            if (!unlock_chain()) { mark("lock_failed"); return 35; }
            Sleep(300); /* Nothing was freed, so it waits for an image again. */
        }
    }
    if (!strcmp(mode, "loss") || loss)
    {
        mark("self_exit");
        if (!strcmp(mode, "exit-slow"))
        {
            DWORD slot = FlsAlloc(detach);
            if (slot == FLS_OUT_OF_INDEXES || !FlsSetValue(slot, &slot)) return 38;
            ExitProcess(71);
        }
        TerminateProcess(GetCurrentProcess(), 71);
        return 25;
    }
    if (!strcmp(mode, "destroy"))
    {
        if (!DestroyWindow(host)) return 26;
        mark("destroyed");
        host = NULL;
    }
    else if (!strcmp(mode, "sync") || !strcmp(mode, "async"))
    {
        UINT flags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE;
        if (!strcmp(mode, "async")) flags |= SWP_ASYNCWINDOWPOS;
        ok = SetWindowPos(child, HWND_BOTTOM, 0, 0, 0, 0, flags);
        mark(ok ? "positioned" : "position_error");
    }
    else if (!strcmp(mode, "ancestor"))
    {
        ok = SetWindowPos(host, NULL, 0, 0, 0, 0,
                          SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        mark(ok ? "positioned" : "position_error");
    }
    if (presenter_loss)
    {
        /* It waits in our hook. In lock-presenter this process also holds the mutex, as if the presenter had
         * ended inside of it. The rest of the host lives on, so nobody abandons the mutex. */
        mark("presenter_lost");
        if (!TerminateThread(presenter_thread, 0) || WaitForSingleObject(presenter_thread, 2000)) return 37;
        presenter = NULL;
    }
    else mark("resume");
    if (isolated && presenter && !SetEvent(release_presenter)) return 31;
    if (reparent)
    {
        /* The presenter works through its messages, then the new parent drops the chain. */
        if (!pump(NULL, 0, 300, FALSE)) return 36;
        mark("reparent"); /* First, the call may wait for the producer. */
        if (!SetParent(pane, second)) mark("position_error");
    }
    ok = pump(pi.hProcess, 0, 6500, TRUE);
    if (hook) UnhookWindowsHookEx(hook);
    CloseHandle(pi.hProcess);
    if (host) DestroyWindow(host);
    if (second) DestroyWindow(second);
    mark(ok ? "done" : "helper_failed");
    return ok ? 0 : 27;
}

#ifndef N4_NO_MAIN /* cycles.c has its own */
int main(int argc, char **argv)
{
    WNDCLASSW cls = {0};
    if (argc == 3 && !strcmp(argv[1], "witness"))
        return witness((HANDLE)(uintptr_t)strtoull(argv[2], NULL, 16));
    SetProcessDPIAware();
    cls.hInstance = GetModuleHandleW(NULL);
    cls.style = CS_OWNDC;
    cls.lpszClassName = L"K1GL";
    cls.lpfnWndProc = DefWindowProcW;
    if (!RegisterClassW(&cls)) return 1;
    if (argc == 3 && (!strcmp(argv[1], "child") || !strcmp(argv[1], "monitor")))
        return burst((HWND)(uintptr_t)strtoull(argv[2], NULL, 16), !strcmp(argv[1], "monitor"));
    if (argc != 2) { puts("Run this probe with run-n4.sh on Wayland."); return 2; }
    cls.style = 0;
    cls.lpszClassName = L"K1Host";
    cls.lpfnWndProc = host_proc;
    if (!RegisterClassW(&cls)) return 1;
    return exercise(argv[1]);
}
#endif
