/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Compare ordinary nonclient calculation with a work-area-based frame. */
#include <windows.h>
#include <stdio.h>

static int custom, calls;
static RECT proposed, returned;
static POINT maxsize;

static BOOL monitor_info(HWND hwnd, MONITORINFO *mi)
{
    mi->cbSize = sizeof(*mi);
    return GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), mi);
}

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    LRESULT result;
    if (msg == WM_NCCALCSIZE && wp)
    {
        NCCALCSIZE_PARAMS *p = (NCCALCSIZE_PARAMS *)lp;
        RECT request = p->rgrc[0];
        MONITORINFO mi;

        if (custom && (!IsZoomed(hwnd) || monitor_info(hwnd, &mi)))
        {
            if (IsZoomed(hwnd)) p->rgrc[0] = mi.rcWork;
            result = 0;
        }
        else result = DefWindowProcW(hwnd, msg, wp, lp);
        proposed = request;
        returned = p->rgrc[0];
        calls++;
        return result;
    }
    result = DefWindowProcW(hwnd, msg, wp, lp);
    if (msg == WM_GETMINMAXINFO) maxsize = ((MINMAXINFO *)lp)->ptMaxSize;
    return result;
}

#define BOX "%ld,%ld,%ld,%ld"
#define EDGES(r) (r).left, (r).top, (r).right, (r).bottom

static BOOL sample(HWND hwnd, const char *phase)
{
    DWORD start = GetTickCount();
    RECT w, c, spi;
    MONITORINFO mi;
    MSG msg;
    POINT pt;

    while (GetTickCount() - start < 900)
    {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        Sleep(10);
    }
    if (!monitor_info(hwnd, &mi) || !GetWindowRect(hwnd, &w) || !GetClientRect(hwnd, &c) ||
        !SystemParametersInfoW(SPI_GETWORKAREA, 0, &spi, 0)) return FALSE;
    pt.x = pt.y = 0;
    if (!ClientToScreen(hwnd, &pt)) return FALSE;
    OffsetRect(&c, pt.x, pt.y);
    printf("phase=%s zoom=%d monitor=" BOX " work=" BOX " spi=" BOX " max=%ldx%ld "
           "window=" BOX " client=" BOX " nc_calls=%d proposed=" BOX " returned=" BOX
           " overflow=%ld,%ld\n", phase, !!IsZoomed(hwnd), EDGES(mi.rcMonitor), EDGES(mi.rcWork),
           EDGES(spi), maxsize.x, maxsize.y, EDGES(w), EDGES(c), calls, EDGES(proposed),
           EDGES(returned), c.right - w.right, c.bottom - w.bottom);
    calls = 0;
    SetRectEmpty(&proposed);
    SetRectEmpty(&returned);
    return TRUE;
}

int main(void)
{
    WNDCLASSW cls = {0};
    SetProcessDPIAware();
    cls.lpfnWndProc = proc;
    cls.hInstance = GetModuleHandleW(NULL);
    cls.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    cls.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    cls.lpszClassName = L"FrameMeasure";
    if (!RegisterClassW(&cls)) return 1;
    for (custom = 0; custom <= 1; custom++)
    {
        HWND hwnd;
        calls = 0;
        maxsize.x = maxsize.y = 0;
        printf("case=%s\n", custom ? "work-client" : "standard");
        hwnd = CreateWindowW(cls.lpszClassName, L"Frame measurement", WS_OVERLAPPEDWINDOW,
                             60, 60, 640, 420, NULL, NULL, cls.hInstance, NULL);
        if (!hwnd) return 2;
        ShowWindow(hwnd, SW_SHOWNORMAL);
        if (!sample(hwnd, "normal")) return 3;
        ShowWindow(hwnd, SW_MAXIMIZE);
        if (!sample(hwnd, "maximize")) return 4;
        ShowWindow(hwnd, SW_RESTORE);
        if (!sample(hwnd, "restore")) return 5;
        if (!SetWindowPos(hwnd, NULL, 70, 70, 710, 440, SWP_NOZORDER | SWP_NOACTIVATE)) return 6;
        ShowWindow(hwnd, SW_MAXIMIZE);
        if (!sample(hwnd, "again")) return 7;
        DestroyWindow(hwnd);
    }
    puts("measurement=complete samples=8");
    return 0;
}
