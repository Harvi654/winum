/* AI-assisted (Codex), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static BOOL setup_gl(HWND hwnd, HDC *dc, HGLRC *rc)
{
    PIXELFORMATDESCRIPTOR pfd = {0};
    int format;
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;
    if (!(*dc = GetDC(hwnd))) return FALSE;
    format = ChoosePixelFormat(*dc, &pfd);
    return format && SetPixelFormat(*dc, format, &pfd) &&
           (*rc = wglCreateContext(*dc)) && wglMakeCurrent(*dc, *rc);
}

static BOOL draw(HDC dc, BOOL r, BOOL g, BOOL b)
{
    glClearColor(r, g, b, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    return !glGetError() && SwapBuffers(dc);
}

#define READY (WM_APP + 1)
#define STEP (WM_APP + 2)
static HWND child;
static unsigned ready;
static DWORD helper_pid;

static LRESULT CALLBACK host_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == READY)
    {
        DWORD pid = 0;
        HWND from = (HWND)lp;
        GetWindowThreadProcessId(from, &pid);
        if (wp != ready + 1 || pid != helper_pid || GetParent(from) != hwnd ||
            (child && child != from)) ready = 99;
        else { child = from; ready++; }
        return 0;
    }
    if (msg == WM_CLOSE) { PostQuitMessage(1); return 0; }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static HWND gl_child(HWND host, int x, int w)
{
    HWND view = CreateWindowW(L"K1GL", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                         x, 40, w, 160, host, NULL, GetModuleHandleW(NULL), NULL);
    if (view && !SetWindowPos(view, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE))
    {
        DestroyWindow(view);
        return NULL;
    }
    return view;
}

static void cleanup(HWND hwnd, HDC dc, HGLRC rc)
{
    if (rc) wglDeleteContext(rc);
    if (dc) ReleaseDC(hwnd, dc);
    if (hwnd) DestroyWindow(hwnd);
}

static int produce(HWND host)
{
    HWND view = gl_child(host, 40, 240);
    HDC dc = NULL;
    HGLRC rc = NULL;
    MSG msg;
    unsigned i;
    if (!view || !setup_gl(view, &dc, &rc)) return 1;
    for (i = 1; i <= 2; i++)
    {
        if (!draw(dc, FALSE, i == 1, i == 2) ||
            !PostMessageW(host, READY, i, (LPARAM)view)) return 2;
        for (;;)
        {
            if (GetMessageW(&msg, NULL, 0, 0) <= 0) return 3;
            if (msg.hwnd == view && msg.message == STEP && msg.wParam == i) break;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    wglMakeCurrent(NULL, NULL);
    cleanup(view, dc, rc);
    return 0;
}

/* Pump CREATE and PRESENT even when waiting for a helper handshake. */
static BOOL pump(HANDLE process, unsigned target, DWORD ms, BOOL exiting)
{
    DWORD start = GetTickCount(), status;
    MSG msg;
    do
    {
        DWORD r = MsgWaitForMultipleObjects(process ? 1 : 0, &process, FALSE, 20, QS_ALLINPUT);
        if (r == WAIT_FAILED) return FALSE;
        if (process && r == WAIT_OBJECT_0)
            return exiting && GetExitCodeProcess(process, &status) && !status;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) return FALSE;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (ready == 99) return FALSE;
            if (GetTickCount() - start >= ms) break;
        }
        if (target && ready == target) return TRUE;
    } while (GetTickCount() - start < ms);
    return !target && !exiting;
}

static BOOL geometry(HWND host, HWND view, int x, int w)
{
    RECT r;
    POINT p = {x, 40};
    return GetParent(view) == host && IsWindowVisible(view) && ClientToScreen(host, &p) &&
           GetWindowRect(view, &r) && r.left == p.x && r.top == p.y &&
           r.right == p.x + w && r.bottom == p.y + 160;
}

static BOOL sample(HWND host, HWND red, HANDLE process, unsigned phase)
{
    static const char *names[] = {"green", "raised", "blue"};
    POINT pt = {0, 0};
    RECT r;
    HDC screen;
    COLORREF overlap, strip, control;
    if (!pump(process, 0, 1200, FALSE) || !GetClientRect(host, &r) ||
        r.right != 400 || r.bottom != 240 || !ClientToScreen(host, &pt) ||
        !geometry(host, red, 160, 200) || !geometry(host, child, 40, 240) ||
        GetTopWindow(host) != (phase ? red : child) || IsIconic(host)) return FALSE;
    screen = GetDC(NULL);
    if (!screen) return FALSE;
    overlap = GetPixel(screen, pt.x + 220, pt.y + 120);
    strip = GetPixel(screen, pt.x + 100, pt.y + 120);
    control = GetPixel(screen, pt.x + 320, pt.y + 120);
    ReleaseDC(NULL, screen);
    printf("case=%s phase=%s top=%s overlap/strip/control_bgr=%08lx/%08lx/%08lx\n",
           process ? "remote" : "local", names[phase], phase ? "red" : "producer",
           overlap, strip, control);
    fflush(stdout);
    return pump(process, 0, 1800, FALSE);
}

static int scene(BOOL remote, BOOL separate)
{
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rect = {0, 0, 400, 240};
    HWND host = NULL, red = NULL;
    HDC dc = NULL, red_dc = NULL;
    HGLRC rc = NULL, red_rc = NULL;
    PROCESS_INFORMATION pi = {0};
    STARTUPINFOW si = {0};
    WCHAR exe[MAX_PATH], cmd[MAX_PATH + 80], *tail;
    DWORD len;
    int result = 1;
    ready = 0;
    child = NULL;
    if (!AdjustWindowRect(&rect, style, FALSE)) return 1;
    host = CreateWindowW(L"K1Host", remote ? L"K1 remote" : L"K1 local", style | WS_VISIBLE,
                         80, 80, rect.right - rect.left, rect.bottom - rect.top,
                         NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!host || !(red = gl_child(host, 160, 200)) ||
        !setup_gl(red, &red_dc, &red_rc) || !draw(red_dc, TRUE, FALSE, FALSE)) goto end;
    if (remote)
    {
        len = GetModuleFileNameW(NULL, exe, MAX_PATH);
        if (!len || len >= MAX_PATH) goto end;
        if (separate)
        {
            tail = wcsrchr(exe, L'\\');
            if (!tail || tail - exe + 1 + wcslen(L"order-helper.exe") >= MAX_PATH) goto end;
            wcscpy(tail + 1, L"order-helper.exe");
        }
        swprintf(cmd, MAX_PATH + 80, L"\"%ls\" child %llx", exe, (unsigned long long)(uintptr_t)host);
        si.cb = sizeof(si);
        if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) goto end;
        CloseHandle(pi.hThread);
        helper_pid = pi.dwProcessId;
        if (!pump(pi.hProcess, 1, 15000, FALSE)) goto end;
    }
    else if (!(child = gl_child(host, 40, 240)) || !setup_gl(child, &dc, &rc) ||
             !draw(dc, FALSE, TRUE, FALSE)) goto end;
    if (!sample(host, red, pi.hProcess, 0) ||
        !SetWindowPos(red, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) ||
        !sample(host, red, pi.hProcess, 1)) goto end;
    if (remote)
    {
        if (!PostMessageW(child, STEP, 1, 0) || !pump(pi.hProcess, 2, 15000, FALSE)) goto end;
    }
    else if (!draw(dc, FALSE, FALSE, TRUE)) goto end;
    if (!sample(host, red, pi.hProcess, 2)) goto end;
    if (remote && (!PostMessageW(child, STEP, 2, 0) || !pump(pi.hProcess, 0, 10000, TRUE))) goto end;
    result = 0;
end:
    if (pi.hProcess)
    {
        if (WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 2);
        CloseHandle(pi.hProcess);
    }
    wglMakeCurrent(NULL, NULL);
    if (!remote) cleanup(child, dc, rc);
    cleanup(red, red_dc, red_rc);
    if (host) DestroyWindow(host);
    printf("case=%s sequence=%s\n", remote ? "remote" : "local", result ? "incomplete" : "complete");
    return result;
}

int main(int argc, char **argv)
{
    WNDCLASSW cls = {0};
    int local, remote;
    SetProcessDPIAware();
    cls.hInstance = GetModuleHandleW(NULL);
    cls.style = CS_OWNDC;
    cls.lpszClassName = L"K1GL";
    cls.lpfnWndProc = DefWindowProcW;
    if (!RegisterClassW(&cls)) return 1;
    if (argc == 3 && !strcmp(argv[1], "child"))
        return produce((HWND)(uintptr_t)strtoull(argv[2], NULL, 16));
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--separate-helper"))) return 1;
    cls.style = 0;
    cls.lpszClassName = L"K1Host";
    cls.lpfnWndProc = host_proc;
    cls.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    if (!RegisterClassW(&cls)) return 1;
    local = scene(FALSE, FALSE);
    remote = scene(TRUE, argc == 2);
    printf("measurement=%s\n", local || remote ? "incomplete" : "complete");
    return local || remote;
}
