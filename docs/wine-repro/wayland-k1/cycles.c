/* What stays behind in the host when its producers come and go? Each cycle starts a new producer in a
 * window of the host. It draws, then it ends in the usual way, is killed, or is killed while it holds the
 * mutex of the swapchain. cycles.py runs this and judges the trace.
 * More cases from the fifth review:
 *   foreign  the window belongs to the host and outlives all producers, which are killed (R27)
 *   vanish   the host destroys that window while a live producer draws into it (R27)
 *   late     the presenter answers a creation after the producer gave up (R27)
 *   busy     the presenter stands still for 800 ms, then goes on, and so must the producer
 *   reuse    old messages of a finished swapchain meet a new one with the same global handle (R26)
 *   pair     two threads of a producer draw into one window, and only the creation for the first one is late (R32)
 *   idle     a producer is killed, then nothing happens in the host (R33)
 *   last     the presenter stands still while a producer draws its last frame and ends in the usual way
 *   other    the same, and before the presenter comes to that frame, a producer in another window gets a swapchain (R45)
 *   change   the same, but another window without a producer changes its size (R45)
 *   open, post, destroy  a request of the producer fails, needs fault.c (R42, R43). With destroy it is the one that gives up
 *            the swapchain of the old size
 *   both     a frame can't be posted, and the producer can't take its image back either, needs fault.c (R49)
 *   export   the images of a swapchain can't be made at first, needs fault.c (R62)
 *   refuse, refuse3, refuseall  the presenter can't give an image back, once, three times in a row or never again, needs fault.c (R169)
 *   gone     the presenter stands still until all images of a live producer are away and it waits for one. Then the window goes away,
 *            and with fault.c the presenter can't lock the swapchain to end it (R180). Without fault.c it is the control
 *   overtaken  the same, but before the presenter comes to the frames, a producer in another window gets a swapchain, and that
 *            makes it look for windows that are gone (R180)
 *   back     between two frames of a live producer the window gets another size, its swapchain is ended, and then it gets the old
 *            size back. With fault.c the presenter can't lock it to end it, so the producer isn't told (R180)
 *   backfail the same, and the first frame after that can't be imported in the producer, so it gives the image back itself (R183).
 *            Needs a test build that looks into the file that WINUM_IMPORT_TEST names, as ../win32u-gl-import-failed
 *   waitfail as idle, but the presenter can't wait for processes, needs fault.c (R39)
 *   allowed, denied  the presenter ends alone, the producer may or may not open its thread (R25)
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define N4_NO_MAIN
#pragma GCC diagnostic ignored "-Wunused-function" /* n4.c has more than we use */
#include "n4.c"

#define WARM 4
#define CYCLES 12

static void say(const char *format, unsigned long a, unsigned long b)
{
    char text[48];
    snprintf(text, sizeof(text), format, a, b);
    mark(text);
}

/* GetProcessHandleCount() always returns the same in Wine, so try the values. */
static unsigned long count_handles(void)
{
    unsigned long count = 0;
    UINT_PTR value;
    DWORD flags;
    for (value = 4; value < 0x8000; value += 4) count += !!GetHandleInformation((HANDLE)value, &flags);
    return count;
}

/* Take the mutex through the local handle of our own swapchain. */
static BOOL lock_own_chain(void)
{
    unsigned i, tries;
    find_chain_lock(); /* only for the functions, older chains may exist */
    if (!p_acquire_mutex) return FALSE;
    for (tries = 0; tries < 50; ++tries, Sleep(5))
        for (i = 0; i < 64; ++i)
        {
            UINT state = ~0u, local = 0x40000000 | (i << 6);
            LARGE_INTEGER timeout = {0};
            struct acquire_mutex args = {local, 0, &timeout, 0, &state, sizeof(state)};
            if (!p_acquire_mutex(&args) && args.size == sizeof(state) && state <= 7) return TRUE;
        }
    return FALSE;
}

static HANDLE ready_event, go_event, new_event; /* named, the same in all processes of a run */

/* Wait for an event or the end of a process, and keep our windows alive. */
static BOOL wait_pumping(HANDLE object, DWORD ms)
{
    DWORD start = GetTickCount();
    DWORD ret;
    while ((ret = WaitForSingleObject(object, 0)) == WAIT_TIMEOUT && GetTickCount() - start < ms)
    {
        pump(NULL, 0, 0, FALSE);
        MsgWaitForMultipleObjects(0, NULL, FALSE, 2, QS_ALLINPUT);
    }
    return ret == WAIT_OBJECT_0;
}

/* What each thread of pair did: SwapBuffers() that returned TRUE. */
static LONG first_drew, second_drew;

/* pair: draws into the window of the other thread, 50 ms after it, so its creation waits behind the late one. */
static DWORD WINAPI second_drawer(void *view)
{
    HDC dc;
    HGLRC rc;
    unsigned i;
    if (!setup_gl(view, &dc, &rc)) return 10;
    SetEvent(ready_event);
    if (WaitForSingleObject(go_event, 20000)) return 13;
    Sleep(50);
    for (i = 0; i < 12; ++i, Sleep(10))
    {
        if (!SwapBuffers(dc)) return 11;
        second_drew++;
    }
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(rc);
    return 0;
}

/* Whose imports fail from now on? */
static BOOL import_test(const char *side)
{
    const char *name = getenv("WINUM_IMPORT_TEST");
    char path[MAX_PATH];
    FILE *file;
    if (!name || strlen(name) > MAX_PATH - 3) return FALSE;
    sprintf(path, "Z:%s", name);
    if (!(file = fopen(path, "w"))) return FALSE;
    fputs(side, file);
    return !fclose(file);
}

static int producer(HWND host, const char *end, unsigned frames)
{
    BOOL foreign = !strcmp(end, "foreign") || !strcmp(end, "vanish") || !strcmp(end, "gone") || !strcmp(end, "overtaken") || !strncmp(end, "back", 4) || !strcmp(end, "late") || !strcmp(end, "pair") || !strcmp(end, "idle")
                   || !strcmp(end, "open") || !strcmp(end, "post") || !strcmp(end, "destroy") || !strcmp(end, "last")
                   || !strcmp(end, "both") || !strcmp(end, "waitfail") || !strcmp(end, "export") || !strncmp(end, "refuse", 6);
    HANDLE thread;
    HWND view;
    HDC dc;
    HGLRC rc;
    unsigned i;
    role = "helper";
    view = foreign ? host : gl_child(host, 40, 240);
    if (!view || !setup_gl(view, &dc, &rc)) return 10;
    if (!strcmp(end, "late") || !strcmp(end, "busy") || !strcmp(end, "new"))
    {
        SetEvent(ready_event);
        if (!wait_pumping(strcmp(end, "new") ? go_event : new_event, 20000)) return 13;
    }
    if (!strcmp(end, "pair"))
    {
        DWORD code = 12;
        if (!(thread = CreateThread(NULL, 0, second_drawer, view, 0, NULL))) return 12;
        if (WaitForSingleObject(go_event, 20000)) return 13;
        for (i = 0; i < 12; ++i, Sleep(10)) first_drew += !!SwapBuffers(dc);
        if (!WaitForSingleObject(thread, 10000)) GetExitCodeThread(thread, &code);
        say("threads drew %lu %lu", first_drew, second_drew);
        say("drew %lu", first_drew + second_drew, 0);
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(rc);
        return code;
    }
    if (!strcmp(end, "vanish") || !strcmp(end, "gone") || !strcmp(end, "overtaken"))
    {
        /* Its window goes away at some point, then the draws may fail, but they must return. */
        BOOL gone = strcmp(end, "vanish");
        for (i = 0; gone && i < 12; ++i) SwapBuffers(dc);
        SetEvent(ready_event);
        if (gone && WaitForSingleObject(go_event, 20000)) return 13;
        for (i = 0; (gone ? IsWindow(view) : WaitForSingleObject(go_event, 0)) && i < 20000; ++i) SwapBuffers(dc);
        say("drew %lu", i, 0);
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(rc);
        return 0;
    }
    if (!strcmp(end, "open"))
    {
        /* This one is not shown. Then nothing happens for a while, and then it goes on. */
        SwapBuffers(dc);
        SetEvent(ready_event);
        if (WaitForSingleObject(go_event, 20000)) return 13;
    }
    for (i = 0; i < frames; ++i)
    {
        if (!strcmp(end, "last") && i == frames - 1)
        {
            SetEvent(ready_event);
            if (WaitForSingleObject(go_event, 20000)) return 13;
        }
        if (!draw(dc, i % 2, TRUE, FALSE) || gl_errors) return 11;
        if (frames <= 20) Sleep(10);
        pump(NULL, 0, 0, FALSE);
    }
    if (!strcmp(end, "old") || !strcmp(end, "allowed") || !strcmp(end, "denied"))
    {
        /* The host now stops or ends the presenter. */
        unsigned more = !strcmp(end, "old") ? 2 : 6;
        DWORD start;
        SetEvent(ready_event);
        if (WaitForSingleObject(go_event, 10000)) return 13;
        start = GetTickCount();
        for (i = 0; i < more; ++i) SwapBuffers(dc);
        say("more %lu ms", GetTickCount() - start, 0);
    }
    if (!strncmp(end, "back", 4))
    {
        SetEvent(ready_event);
        if (WaitForSingleObject(go_event, 20000)) return 13;
        if (!strcmp(end, "backfail"))
        {
            BOOL ret = import_test("producer") && draw(dc, 0, TRUE, FALSE);
            if (!import_test("none") || !ret) return 14;
            mark("one import failed");
        }
        for (i = 0; i < 6; ++i, Sleep(10)) if (!draw(dc, i % 2, TRUE, FALSE) || gl_errors) return 11;
        frames += i;
    }
    if (!strcmp(end, "destroy"))
    {
        /* Another size needs another swapchain. The host is not told that the old one is not used any more, and nothing else
         * happens while the window and this process live. */
        RECT rect;
        if (!SetWindowPos(view, NULL, 0, 0, 160, 90, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)
            || !GetClientRect(view, &rect) || rect.right != 160 || rect.bottom != 90) return 24;
        if (!draw(dc, 0, TRUE, FALSE) || gl_errors) return 11;
        SetEvent(ready_event);
        if (WaitForSingleObject(go_event, 20000)) return 13;
    }
    say("drew %lu", frames + (!strcmp(end, "open") || !strcmp(end, "destroy")), 0);
    if (!strcmp(end, "locked") && !lock_own_chain()) return 12;
    if (!strcmp(end, "kill") || !strcmp(end, "locked") || !strcmp(end, "foreign") || !strcmp(end, "idle")
        || !strcmp(end, "waitfail"))
        TerminateProcess(GetCurrentProcess(), 71);
    wglMakeCurrent(NULL, NULL);
    cleanup(foreign ? NULL : view, foreign ? NULL : dc, rc);
    return 0;
}

/* Runs one window procedure thread that often stops the presenter for a while, also inside its work. */
static volatile LONG stop_slow, stopped, stop_failed;
static DWORD WINAPI slow_presenter(void *thread)
{
    while (!stop_slow)
    {
        if (SuspendThread(thread) == ~0u) InterlockedIncrement(&stop_failed);
        Sleep(40);
        if (ResumeThread(thread) != 1) InterlockedIncrement(&stop_failed);
        else InterlockedIncrement(&stopped);
        Sleep(3);
    }
    return 0;
}

static HANDLE open_presenter(HWND host)
{
    DWORD pid = 0, tid = GetWindowThreadProcessId((HWND)GetPropW(host, L"__wine_swapchain_presenter"), &pid);
    if (!tid || pid != GetCurrentProcessId()) return NULL;
    return OpenThread(THREAD_SUSPEND_RESUME | THREAD_TERMINATE | SYNCHRONIZE | WRITE_DAC, FALSE, tid);
}

static BOOL start_producer(HWND window, const char *end, unsigned frames, PROCESS_INFORMATION *pi)
{
    STARTUPINFOW si = {.cb = sizeof(si)};
    WCHAR cmd[128];
    ResetEvent(ready_event);
    ResetEvent(go_event);
    swprintf(cmd, 128, L"order-helper.exe produce %lx %hs %u", (unsigned long)(uintptr_t)window, end, frames);
    return CreateProcessW(L"C:\\order-helper.exe", cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, pi);
}

static BOOL finish_producer(PROCESS_INFORMATION *pi, DWORD ms)
{
    DWORD code = 0;
    if (!wait_pumping(pi->hProcess, ms)) { mark("producer_stuck"); return FALSE; }
    GetExitCodeProcess(pi->hProcess, &code);
    CloseHandle(pi->hThread);
    CloseHandle(pi->hProcess);
    pump(NULL, 0, 150, FALSE);
    say("cycle code=%lu handles=%lu", code, count_handles());
    return TRUE;
}

/* Nobody may open the object any more. */
static BOOL deny_all(HANDLE object)
{
    SECURITY_DESCRIPTOR sd;
    ACL acl;
    return InitializeSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION) && InitializeAcl(&acl, sizeof(acl), ACL_REVISION)
           && SetSecurityDescriptorDacl(&sd, TRUE, &acl, FALSE)
           && SetKernelObjectSecurity(object, DACL_SECURITY_INFORMATION, &sd);
}

/* The server hands out global handles in turn. Go round until the next one is the first of the only swapchain. */
static BOOL aim_at_chain(void)
{
    struct { UINT64 value; UINT global, local; } create = {0};
    LONG (WINAPI *p_create)(void *), (WINAPI *p_destroy)(const UINT *), (WINAPI *p_close)(const UINT *);
    HMODULE gdi = GetModuleHandleW(L"gdi32.dll");
    union { FARPROC proc; void *ptr; } u;
    UINT first = 0;
    unsigned i, found = 0;

    u.proc = GetProcAddress(gdi, "D3DKMTCreateKeyedMutex"); memcpy(&p_create, &u.ptr, sizeof(p_create));
    u.proc = GetProcAddress(gdi, "D3DKMTDestroyKeyedMutex"); memcpy(&p_destroy, &u.ptr, sizeof(p_destroy));
    u.proc = GetProcAddress(gdi, "D3DKMTDestroySynchronizationObject"); memcpy(&p_close, &u.ptr, sizeof(p_close));
    find_chain_lock(); /* only for the functions */
    if (!p_create || !p_close || !p_destroy || !p_open_mutex) return FALSE;
    if (chain_mutex) p_destroy(&chain_mutex);
    if (chain_sync) p_close(&chain_sync);
    for (i = 0; i < 1024; ++i)
    {
        UINT state = ~0u, global = 0x40000002 | (i << 6);
        struct open_mutex mutex = {global, 0, &state, sizeof(state)};
        if (p_open_mutex(&mutex)) continue;
        p_destroy(&mutex.local);
        if (state > 7) continue;
        first = global - 3 * 0x40; /* three images are created before it */
        found++;
    }
    if (found != 1) return FALSE;
    for (i = 0; i < 5000; ++i)
    {
        create.value = 0;
        if (p_create(&create) || p_destroy(&create.local)) return FALSE;
        if (create.global == first - 0x40) return TRUE;
    }
    return FALSE;
}

/* reuse: the first producer ends while the presenter stands still, so its last messages stay in the queue.
 * The creation for the second one is a sent message and overtakes them. */
static int reuse(HWND host)
{
    PROCESS_INFORMATION pi, second;
    struct { UINT64 value; UINT global, local; } first = {0};
    LONG (WINAPI *p_create)(void *);
    union { FARPROC proc; void *ptr; } u;
    HANDLE thread;
    LONG (WINAPI *p_destroy)(const UINT *);
    /* a free handle has to come before those of the swapchain */
    u.proc = GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "D3DKMTCreateKeyedMutex");
    memcpy(&p_create, &u.ptr, sizeof(p_create));
    u.proc = GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "D3DKMTDestroyKeyedMutex");
    memcpy(&p_destroy, &u.ptr, sizeof(p_destroy));
    if (!p_create || !p_destroy || p_create(&first) || p_destroy(&first.local)) return 24;
    /* The second one starts first. It would inherit the handles of the swapchain, and keep its global ones in use. */
    if (!start_producer(host, "new", 12, &second) || !wait_pumping(ready_event, 15000)) return 21;
    if (!start_producer(host, "old", 12, &pi) || !wait_pumping(ready_event, 15000)) return 21;
    if (!(thread = open_presenter(host)) || SuspendThread(thread)) return 23;
    SetEvent(go_event);
    if (!finish_producer(&pi, 15000)) return 22;
    if (!aim_at_chain()) { mark("aim_failed"); return 24; }
    if (!SetEvent(new_event)) return 21;
    Sleep(80); /* the creation comes within this time, and does not time out yet */
    if (ResumeThread(thread) != 1) return 23;
    CloseHandle(thread);
    return finish_producer(&second, 15000) ? 0 : 22;
}

/* The first producer starts the presenter and loads what the host needs. What the host has after the second one is the
 * number to compare with. */
static BOOL warm_up(HWND host)
{
    PROCESS_INFORMATION pi;
    unsigned i;
    for (i = 0; i < 2; ++i) if (!start_producer(host, "quit", 12, &pi) || !finish_producer(&pi, 15000)) return FALSE;
    return TRUE;
}

/* A producer ends while its last frame waits in the queue of the presenter. Before the presenter comes to it, something
 * happens for another window that makes it look for producers that have ended. */
static int two_views(HWND host, const char *end)
{
    PROCESS_INFORMATION pi, second;
    HWND view = gl_child(host, 40, 200), view2 = gl_child(host, 250, 200);
    BOOL other = !strcmp(end, "other");
    HANDLE thread;

    if (!view || !view2 || !warm_up(host)) return 21;
    if (other && (!start_producer(view2, "new", 12, &second) || !wait_pumping(ready_event, 15000))) return 21;
    if (!start_producer(view, "last", 12, &pi) || !wait_pumping(ready_event, 15000)) return 21;
    pump(NULL, 0, 100, FALSE);
    if (!(thread = open_presenter(host)) || SuspendThread(thread)) return 23;
    if (!other)
    {
        /* this message is before the last frame in the queue */
        RECT rect;
        if (!SetWindowPos(view2, NULL, 0, 0, 150, 90, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)
            || !GetClientRect(view2, &rect) || rect.right != 150 || rect.bottom != 90) return 24;
        mark("changed");
    }
    SetEvent(go_event);
    if (!finish_producer(&pi, 15000)) return 22;
    if (other)
    {
        if (!SetEvent(new_event)) return 21;
        Sleep(80); /* the creation is a sent message and overtakes the frame, and it does not time out yet */
    }
    if (ResumeThread(thread) != 1) return 23;
    CloseHandle(thread);
    pump(NULL, 0, 200, FALSE);
    return !other || finish_producer(&second, 15000) ? 0 : 22;
}

/* A producer waits for an image while its window goes away and the presenter, which is late, ends the swapchain. */
static int window_gone(HWND host, const char *end)
{
    PROCESS_INFORMATION pi, second;
    HWND view = gl_child(host, 40, 200), view2 = gl_child(host, 250, 200);
    BOOL other = !strcmp(end, "overtaken");
    HANDLE thread;
    if (!view || !view2 || !warm_up(host)) return 21;
    if (other && (!start_producer(view2, "new", 12, &second) || !wait_pumping(ready_event, 15000))) return 21;
    if (!start_producer(view, end, 12, &pi) || !wait_pumping(ready_event, 15000)) return 21;
    pump(NULL, 0, 200, FALSE);
    /* it has nothing to do now, so it holds no lock */
    if (!(thread = open_presenter(host)) || SuspendThread(thread)) return 23;
    SetEvent(go_event);
    pump(NULL, 0, 300, FALSE); /* time for three frames, then the producer waits */
    if (!PostThreadMessageW(GetCurrentThreadId(), WM_APP + 62, 0, 0)) return 24; /* for fault.c */
    DestroyWindow(view);
    mark("window_gone");
    if (other)
    {
        if (!SetEvent(new_event)) return 21;
        Sleep(80); /* the creation is a sent message and overtakes the frames, and it does not time out yet */
    }
    if (ResumeThread(thread) != 1) return 23;
    CloseHandle(thread);
    if (!finish_producer(&pi, 8000)) return 22;
    return !other || finish_producer(&second, 15000) ? 0 : 22;
}

static int size_back(HWND host, const char *end)
{
    PROCESS_INFORMATION pi;
    HWND view = gl_child(host, 40, 200);
    RECT old, rect;
    if (!view || !warm_up(host) || !GetClientRect(view, &old)) return 21;
    if (!start_producer(view, end, 12, &pi) || !wait_pumping(ready_event, 15000)) return 21;
    pump(NULL, 0, 200, FALSE);
    if (!PostThreadMessageW(GetCurrentThreadId(), WM_APP + 62, 0, 0)) return 24; /* for fault.c */
    if (!SetWindowPos(view, NULL, 0, 0, 150, 90, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)) return 24;
    pump(NULL, 0, 300, FALSE);
    if (!SetWindowPos(view, NULL, 0, 0, old.right, old.bottom, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)
        || !GetClientRect(view, &rect) || !EqualRect(&old, &rect)) return 24;
    mark("size_back");
    pump(NULL, 0, 300, FALSE);
    SetEvent(go_event);
    return finish_producer(&pi, 8000) ? 0 : 22;
}

/* The window of the host stays, and nobody creates another swapchain or changes a window after the producer was killed. */
static int one_view(HWND host, const char *end)
{
    PROCESS_INFORMATION pi;
    HWND view = gl_child(host, 40, 240);
    if (!view || !warm_up(host)) return 21;
    if ((!strcmp(end, "export") || !strncmp(end, "refuse", 6)) && !PostThreadMessageW(GetCurrentThreadId(), WM_APP + 62, 0, 0)) return 24; /* for fault.c */
    if (!start_producer(view, end, 12, &pi)) return 21;
    if (!strcmp(end, "pair"))
    {
        /* Both creations wait for the presenter. The first one gives up after 100 ms and is cancelled, the second one,
         * which came 50 ms later, does not. */
        HANDLE thread;
        if (!wait_pumping(ready_event, 15000) || !(thread = open_presenter(host)) || SuspendThread(thread)) return 23;
        SetEvent(go_event);
        Sleep(125);
        if (ResumeThread(thread) != 1) return 23;
        CloseHandle(thread);
    }
    if (!strcmp(end, "last"))
    {
        HANDLE thread;
        if (!wait_pumping(ready_event, 15000)) return 21;
        pump(NULL, 0, 100, FALSE);
        if (!(thread = open_presenter(host)) || SuspendThread(thread)) return 23;
        SetEvent(go_event);
        if (!wait_pumping(pi.hProcess, 15000)) return 22;
        if (ResumeThread(thread) != 1) return 23;
        CloseHandle(thread);
    }
    if (!strcmp(end, "open") || !strcmp(end, "destroy"))
    {
        if (!wait_pumping(ready_event, 15000)) return 21;
        pump(NULL, 0, 1000, FALSE);
        say("idle handles=%lu", count_handles(), 0);
        if (WaitForSingleObject(pi.hProcess, 0) != WAIT_TIMEOUT) return 22; /* it has to be alive */
        SetEvent(go_event);
    }
    if (!finish_producer(&pi, 15000)) return 21;
    if (!strcmp(end, "idle") || !strcmp(end, "waitfail"))
    {
        pump(NULL, 0, 1000, FALSE);
        say("idle handles=%lu", count_handles(), 0);
    }
    return 0;
}

static int cycles(const char *end)
{
    BOOL slow = !strcmp(end, "slow"), foreign = !strcmp(end, "foreign"), vanish = !strcmp(end, "vanish");
    BOOL busy = !strcmp(end, "busy"), late = busy || !strcmp(end, "late"), denied = !strcmp(end, "denied"), loss = denied || !strcmp(end, "allowed");
    unsigned i, count = slow || loss ? 2 : busy ? 4 : WARM + CYCLES; /* the first one of two starts the presenter */
    HANDLE delay = NULL, thread = NULL;
    HWND view = NULL;
    HWND host = CreateWindowW(L"K1Host", L"K1 cycles", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                              80, 80, 500, 360, NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!host) return 20;
    pump(NULL, 0, 500, FALSE);
    if (!strcmp(end, "reuse"))
    {
        int ret = reuse(host);
        if (ret) return ret;
        count = 0;
    }
    if (!strcmp(end, "pair") || !strcmp(end, "idle") || !strcmp(end, "open") || !strcmp(end, "post") || !strcmp(end, "destroy")
        || !strcmp(end, "last") || !strcmp(end, "both") || !strcmp(end, "waitfail") || !strcmp(end, "export") || !strncmp(end, "refuse", 6))
    {
        int ret = one_view(host, end);
        if (ret) return ret;
        count = 0;
    }
    if (!strcmp(end, "gone") || !strcmp(end, "overtaken") || !strncmp(end, "back", 4))
    {
        int ret = !strncmp(end, "back", 4) ? size_back(host, end) : window_gone(host, end);
        if (ret) return ret;
        count = 0;
    }
    if (!strcmp(end, "other") || !strcmp(end, "change"))
    {
        int ret = two_views(host, end);
        if (ret) return ret;
        count = 0;
    }
    for (i = 0; i < count; ++i)
    {
        PROCESS_INFORMATION pi;
        if ((foreign || vanish || (late && !busy)) && !view && !(view = gl_child(host, 40, 240))) return 20;
        if (i && (slow || late || loss) && !thread && !(thread = open_presenter(host))) return 23;
        if (i && slow && !(delay = CreateThread(NULL, 0, slow_presenter, thread, 0, NULL))) return 23;
        if (i && denied && (!deny_all(thread) || !deny_all(GetCurrentProcess()))) return 25;
        if (!start_producer(view ? view : host, i || !loss ? end : "quit", slow && i ? 100 : busy && i ? 20 : 12, &pi)) return 21;
        if (vanish)
        {
            if (!wait_pumping(ready_event, 15000)) return 21;
            pump(NULL, 0, 200 + 7 * i, FALSE);
            DestroyWindow(view);
            view = NULL;
            pump(NULL, 0, 200, FALSE);
            SetEvent(go_event);
        }
        if (late)
        {
            if (!wait_pumping(ready_event, 15000)) return 21;
            if (i && busy && SuspendThread(thread)) return 23;
            SetEvent(go_event);
            if (i && !busy)
            {
                /* A creation that did not begin is dropped with its sender, so stop the presenter at
                 * different places inside of it. */
                LARGE_INTEGER freq, from, now;
                QueryPerformanceFrequency(&freq);
                QueryPerformanceCounter(&from);
                do QueryPerformanceCounter(&now);
                while (now.QuadPart - from.QuadPart < freq.QuadPart * i / 2500);
                if (SuspendThread(thread)) return 23;
            }
            if (i) pump(NULL, 0, busy ? 800 : 250, FALSE);
            if (i && ResumeThread(thread) != 1) return 23;
        }
        if (i && loss)
        {
            if (!wait_pumping(ready_event, 15000)) return 21;
            if (!TerminateThread(thread, 0) || WaitForSingleObject(thread, 2000)) return 23;
            mark("presenter_lost");
            SetEvent(go_event);
        }
        if (!finish_producer(&pi, loss || busy ? 8000 : 25000)) return 22;
    }
    if (delay)
    {
        stop_slow = 1;
        if (WaitForSingleObject(delay, 5000)) return 23;
        CloseHandle(delay);
        say("stopped %lu failed %lu", stopped, stop_failed);
    }
    if (thread) CloseHandle(thread);
    DestroyWindow(host);
    pump(NULL, 0, 300, FALSE);
    say("closed handles=%lu", count_handles(), 0);
    return 0;
}

int main(int argc, char **argv)
{
    WNDCLASSW cls = {0};
    ready_event = CreateEventW(NULL, FALSE, FALSE, L"k1-cycles-ready");
    go_event = CreateEventW(NULL, TRUE, FALSE, L"k1-cycles-go");
    new_event = CreateEventW(NULL, TRUE, FALSE, L"k1-cycles-new");
    if (!ready_event || !go_event || !new_event) return 1;
    SetProcessDPIAware();
    cls.hInstance = GetModuleHandleW(NULL);
    cls.style = CS_OWNDC;
    cls.lpszClassName = L"K1GL";
    cls.lpfnWndProc = DefWindowProcW;
    if (!RegisterClassW(&cls)) return 1;
    if (argc == 5 && !strcmp(argv[1], "produce"))
        return producer((HWND)(uintptr_t)strtoull(argv[2], NULL, 16), argv[3], atoi(argv[4]));
    if (argc != 2) return 2;
    cls.style = 0;
    cls.lpszClassName = L"K1Host";
    cls.lpfnWndProc = host_proc;
    if (!RegisterClassW(&cls)) return 1;
    return cycles(argv[1]);
}
