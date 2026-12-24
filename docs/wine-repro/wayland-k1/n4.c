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

static HANDLE fourth_start, owner;
static LONG in_fourth;

static DWORD WINAPI check_owner(void *unused)
{
    if (WaitForSingleObject(fourth_start, 20000) != WAIT_OBJECT_0) return 0;
    for (int i = 0; i < 2; ++i)
    {
        if (WaitForSingleObject(owner, 2000) != WAIT_TIMEOUT) break;
        if (!InterlockedCompareExchange(&in_fourth, 0, 0)) break;
        mark(i ? "live4" : "live2");
    }
    return 0;
}

static int burst(HWND host)
{
    HWND view;
    HDC dc;
    HGLRC rc;
    MSG msg;
    unsigned i;
    role = "helper";
    view = gl_child(host, 40, 240);
    if (!view || !setup_gl(view, &dc, &rc)) return 10;
    fourth_start = CreateEventW(NULL, TRUE, FALSE, NULL);
    owner = OpenThread(SYNCHRONIZE, FALSE, GetCurrentThreadId());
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

static int exercise(const char *mode)
{
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    WCHAR cmd[128];
    HWND host;
    DWORD start;
    BOOL ok;
    host = CreateWindowW(L"K1Host", L"K1-N4", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE,
                         80, 80, 500, 360, NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!host) return 20;
    si.cb = sizeof(si);
    swprintf(cmd, 128, L"order-helper.exe child %lx", (unsigned long)(uintptr_t)host);
    if (!CreateProcessW(L"C:\\order-helper.exe", cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) return 21;
    CloseHandle(pi.hThread);
    helper_pid = pi.dwProcessId;
    if (!pump(pi.hProcess, 1, 15000, FALSE) || !pump(pi.hProcess, 0, 400, FALSE)) return 22;
    mark("pause");
    if (!PostMessageW(child, STEP, 1, 0)) return 23;
    start = GetTickCount();
    /* No dispatch here. The external observer checks the trace before acting. */
    while (GetFileAttributesW(L"C:\\n4-go") == INVALID_FILE_ATTRIBUTES)
    {
        if (GetTickCount() - start > 10000) { mark("gate_timeout"); return 24; }
        Sleep(20);
    }
    mark("action");
    if (!strcmp(mode, "loss"))
    {
        mark("self_exit");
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
    mark("resume");
    ok = pump(pi.hProcess, 0, 6500, TRUE);
    CloseHandle(pi.hProcess);
    if (host) DestroyWindow(host);
    mark(ok ? "done" : "helper_failed");
    return ok ? 0 : 27;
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
    if (argc == 3 && !strcmp(argv[1], "child"))
        return burst((HWND)(uintptr_t)strtoull(argv[2], NULL, 16));
    if (argc != 2) { puts("Run this probe with run-n4.sh on Wayland."); return 2; }
    cls.style = 0;
    cls.lpszClassName = L"K1Host";
    cls.lpfnWndProc = host_proc;
    if (!RegisterClassW(&cls)) return 1;
    return exercise(argv[1]);
}
