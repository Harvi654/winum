/* What stays behind in the host when its producers come and go? Each cycle starts a new producer in a
 * window of the host. It draws, then it ends in the usual way, is killed, or is killed while it holds the
 * mutex of the swapchain. cycles.py runs this and judges the trace.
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

static int producer(HWND host, const char *end, unsigned frames)
{
    HWND view;
    HDC dc;
    HGLRC rc;
    unsigned i;
    role = "helper";
    if (!(view = gl_child(host, 40, 240)) || !setup_gl(view, &dc, &rc)) return 10;
    for (i = 0; i < frames; ++i)
    {
        if (!draw(dc, i % 2, TRUE, FALSE) || gl_errors) return 11;
        if (frames <= 20) Sleep(10);
        pump(NULL, 0, 0, FALSE);
    }
    say("drew %lu", frames, 0);
    if (!strcmp(end, "locked") && !lock_own_chain()) return 12;
    if (strcmp(end, "quit") && strcmp(end, "slow")) TerminateProcess(GetCurrentProcess(), 71);
    wglMakeCurrent(NULL, NULL);
    cleanup(view, dc, rc);
    return 0;
}

/* Runs one window procedure thread that often stops the presenter for a while, also inside its work. */
static volatile LONG stop_slow;
static DWORD WINAPI slow_presenter(void *thread)
{
    while (!stop_slow)
    {
        SuspendThread(thread);
        Sleep(40);
        ResumeThread(thread);
        Sleep(3);
    }
    return 0;
}

static int cycles(const char *end)
{
    BOOL slow = !strcmp(end, "slow");
    unsigned i, count = slow ? 1 : WARM + CYCLES;
    HANDLE delay = NULL;
    HWND host = CreateWindowW(L"K1Host", L"K1 cycles", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                              80, 80, 500, 360, NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!host) return 20;
    pump(NULL, 0, 500, FALSE);
    if (slow) count = 2; /* the first one starts the presenter */
    for (i = 0; i < count; ++i)
    {
        STARTUPINFOW si = {.cb = sizeof(si)};
        PROCESS_INFORMATION pi;
        DWORD code = 0, start = GetTickCount();
        WCHAR cmd[128];
        swprintf(cmd, 128, L"order-helper.exe produce %lx %hs %u", (unsigned long)(uintptr_t)host, end, slow && i ? 100 : 12);
        if (slow && i)
        {
            DWORD tid = GetWindowThreadProcessId((HWND)GetPropW(host, L"__wine_swapchain_presenter"), NULL);
            HANDLE thread = tid ? OpenThread(THREAD_SUSPEND_RESUME, FALSE, tid) : NULL;
            if (!thread || !(delay = CreateThread(NULL, 0, slow_presenter, thread, 0, NULL))) return 23;
        }
        if (!CreateProcessW(L"C:\\order-helper.exe", cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) return 21;
        while (WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT && GetTickCount() - start < 25000)
            pump(NULL, 0, 20, FALSE);
        if (WaitForSingleObject(pi.hProcess, 0) != WAIT_OBJECT_0) { mark("producer_stuck"); return 22; }
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        pump(NULL, 0, 150, FALSE);
        say("cycle code=%lu handles=%lu", code, count_handles());
    }
    if (delay) { stop_slow = 1; WaitForSingleObject(delay, 5000); }
    DestroyWindow(host);
    pump(NULL, 0, 300, FALSE);
    say("closed handles=%lu", count_handles(), 0);
    return 0;
}

int main(int argc, char **argv)
{
    WNDCLASSW cls = {0};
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
