/* Wine frame/maximize test for the Wayland driver. The client area is pure
 * green, a child window in the lower half is pure blue (OpenGL), the rects are
 * logged on stdout.
 * args: [dpi] [custom] [max] [nogl] [remote] [lazy] [noclip] [late]
 *   dpi     per-monitor DPI aware (v2)
 *   custom  a maximized window's client area is the monitor work area (WM_NCCALCSIZE),
 *           like Inventor's custom frame
 *   remote  the GL child is created by a second process (like WebView2's GPU process)
 *   lazy    the GL child draws only when its window changes (WM_SIZE/WM_PAINT)
 *   noclip  no WS_CLIPCHILDREN on the main window
 *   late    the GL child draws once more 1 s after each change
 *   busy    the main window's thread sleeps 300 ms each second
 * "child HWND" (internal) runs the remote GL child. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GL/gl.h>

static BOOL custom, use_gl = TRUE, remote, is_child_proc, lazy, noclip, late, busy;
static RECT last_layout;
static BOOL tracking;  /* TME_LEAVE requested for the GL child */
static HWND parent_hwnd;
static HWND main_hwnd, child;
static HGLRC glrc;

static void log_state(const char *why)
{
    RECT w, c; MONITORINFO mi = {sizeof(mi)};
    if (!main_hwnd) return;
    GetWindowRect(main_hwnd, &w); GetClientRect(main_hwnd, &c);
    GetMonitorInfoW(MonitorFromWindow(main_hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    printf("%s max=%d window=(%ld,%ld)-(%ld,%ld) client=%ldx%ld work=(%ld,%ld)-(%ld,%ld) mon=(%ld,%ld)-(%ld,%ld)\n", why,
           IsZoomed(main_hwnd), w.left, w.top, w.right, w.bottom, c.right, c.bottom,
           mi.rcWork.left, mi.rcWork.top, mi.rcWork.right, mi.rcWork.bottom,
           mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right, mi.rcMonitor.bottom);
}

static void gl_paint(void)
{
    HDC dc;
    if (!glrc) return;
    dc = GetDC(child);
    wglMakeCurrent(dc, glrc);
    glClearColor(0, 0, 1, 1); glClear(GL_COLOR_BUFFER_BIT);
    SwapBuffers(dc);
    ReleaseDC(child, dc);
}

static void layout(void)
{
    RECT c; GetClientRect(is_child_proc ? parent_hwnd : main_hwnd, &c);
    if (lazy && EqualRect(&c, &last_layout)) return;
    last_layout = c;
    if (child) MoveWindow(child, c.right / 4, c.bottom / 2, c.right / 2, c.bottom / 2 - 20, TRUE);
    if (child && late) SetTimer(child, 2, 1000, NULL);
}

static LRESULT CALLBACK child_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_PAINT) { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); gl_paint(); return 0; }
    if (m == WM_SIZE) { gl_paint(); return 0; }
    if (m == WM_TIMER && w == 2) { KillTimer(h, 2); gl_paint(); return 0; }
    if (m == WM_TIMER) { layout(); if (!lazy) gl_paint(); return 0; }
    if (m == WM_MOUSEMOVE)
    {
        /* like Chromium: track the mouse leaving on each move while not tracking */
        TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, h, 0};
        printf("mouse move %lu (%d,%d) tracking=%d\n", GetTickCount(), (short)LOWORD(l), (short)HIWORD(l), tracking);
        if (!tracking) tracking = TrackMouseEvent(&tme);
        fflush(stdout);
        return 0;
    }
    if (m == WM_MOUSELEAVE)
    {
        tracking = FALSE;
        printf("mouse leave %lu\n", GetTickCount()); fflush(stdout);
        return 0;
    }
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(h, m, w, l);
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_NCCALCSIZE:
        /* like Inventor's custom frame: a maximized window's client is the work area */
        if (custom && w && IsZoomed(h))
        {
            NCCALCSIZE_PARAMS *p = (NCCALCSIZE_PARAMS *)l;
            MONITORINFO mi = {sizeof(mi)};
            GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi);
            p->rgrc[0] = mi.rcWork;
            return 0;
        }
        break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps; RECT r; HDC dc = BeginPaint(h, &ps);
        HBRUSH b = CreateSolidBrush(RGB(0, 255, 0));
        GetClientRect(h, &r); FillRect(dc, &r, b); DeleteObject(b);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: layout(); log_state("size"); return 0;
    case WM_TIMER:
        if (w == 3) { Sleep(300); return 0; } /* busy: the UI thread blocked 300 ms each second */
        if (is_child_proc) layout();
        gl_paint(); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int main(int argc, char **argv)
{
    WNDCLASSW wc = {0}; MSG msg; int i; BOOL max = FALSE;
    setvbuf(stdout, NULL, _IONBF, 0);
    for (i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "dpi")) SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        if (!strcmp(argv[i], "custom")) custom = TRUE;
        if (!strcmp(argv[i], "max")) max = TRUE;
        if (!strcmp(argv[i], "nogl")) use_gl = FALSE;
        if (!strcmp(argv[i], "remote")) remote = TRUE;
        if (!strcmp(argv[i], "lazy")) lazy = TRUE;
        if (!strcmp(argv[i], "noclip")) noclip = TRUE;
        if (!strcmp(argv[i], "late")) late = TRUE;
        if (!strcmp(argv[i], "busy")) busy = TRUE;
        if (!strcmp(argv[i], "child") && i + 1 < argc) { is_child_proc = TRUE; parent_hwnd = (HWND)(ULONG_PTR)strtoull(argv[++i], NULL, 16); }
    }
    wc.lpfnWndProc = wnd_proc; wc.lpszClassName = L"frametest"; wc.hCursor = LoadCursor(0, IDC_ARROW);
    RegisterClassW(&wc);
    wc.lpfnWndProc = child_proc; wc.lpszClassName = L"frametestgl"; wc.style = CS_OWNDC;
    RegisterClassW(&wc);
    if (is_child_proc)
    {
        PIXELFORMATDESCRIPTOR pfd = {sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
                                     PFD_TYPE_RGBA, 32};
        HDC dc;
        child = CreateWindowExW(0, L"frametestgl", L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, parent_hwnd, 0, 0, 0);
        dc = GetDC(child);
        SetPixelFormat(dc, ChoosePixelFormat(dc, &pfd), &pfd);
        glrc = wglCreateContext(dc);
        printf("remote gl child %p context %p\n", child, glrc);
        ReleaseDC(child, dc);
        layout();
        SetTimer(child, 1, 200, NULL);
        while (GetMessageW(&msg, 0, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        return 0;
    }
    main_hwnd = CreateWindowExW(0, L"frametest", L"frametest", WS_OVERLAPPEDWINDOW | (noclip ? 0 : WS_CLIPCHILDREN),
                                100, 100, 900, 700, 0, 0, 0, 0);
    if (remote)
    {
        char cmd[MAX_PATH + 64], exe[MAX_PATH];
        STARTUPINFOA si = {sizeof(si)}; PROCESS_INFORMATION pi;
        GetModuleFileNameA(NULL, exe, sizeof(exe));
        sprintf(cmd, "\"%s\" %s %s child %p", exe, argc > 1 && !strcmp(argv[1], "dpi") ? "dpi" : "", lazy ? (late ? "lazy late" : "lazy") : "", main_hwnd);
        printf("spawn %s: %d\n", cmd, CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi));
    }
    else if (use_gl)
    {
        PIXELFORMATDESCRIPTOR pfd = {sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
                                     PFD_TYPE_RGBA, 32};
        HDC dc;
        child = CreateWindowExW(0, L"frametestgl", L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, main_hwnd, 0, 0, 0);
        dc = GetDC(child);
        SetPixelFormat(dc, ChoosePixelFormat(dc, &pfd), &pfd);
        glrc = wglCreateContext(dc);
        printf("gl context %p\n", glrc);
        ReleaseDC(child, dc);
        SetTimer(main_hwnd, 1, 200, NULL);
    }
    if (busy) SetTimer(main_hwnd, 3, 1000, NULL);
    ShowWindow(main_hwnd, max ? SW_SHOWMAXIMIZED : SW_SHOW);
    layout(); log_state("shown");
    while (GetMessageW(&msg, 0, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
