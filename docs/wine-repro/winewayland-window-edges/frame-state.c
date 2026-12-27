/* MEASURE: what a program is told about the frame of a window, the taskbar and the desktop composition.
 *
 * A program that draws its own frame decides from these answers how much of the window it leaves for the frame.
 * Prints numbers only, expects nothing. Build it twice, the answers can depend on the version of Windows that a
 * program was made for:  -Wl,--major-subsystem-version,5 (and 1 as the minor)  and  6.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

static HRESULT (WINAPI *pDwmGetWindowAttribute)(HWND, DWORD, void *, DWORD);
static HRESULT (WINAPI *pDwmIsCompositionEnabled)(BOOL *);
static HRESULT (WINAPI *pDwmGetColorizationColor)(DWORD *, BOOL *);
static HRESULT (WINAPI *pDwmExtendFrameIntoClientArea)(HWND, const int *);
static BOOL (WINAPI *pDwmDefWindowProc)(HWND, UINT, WPARAM, LPARAM, LRESULT *);
static BOOL (WINAPI *pIsCompositionActive)(void);
static BOOL (WINAPI *pIsAppThemed)(void);
static BOOL (WINAPI *pIsThemeActive)(void);
static BOOL (WINAPI *pSystemParametersInfoForDpi)(UINT, UINT, void *, UINT, UINT);
static int (WINAPI *pGetSystemMetricsForDpi)(int, UINT);

static void pump(DWORD ms)
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    do
    {
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
        Sleep(5);
    } while ((INT)(end - GetTickCount()) > 0);
}

static void insets(const char *name, const RECT *outer, const RECT *inner)
{
    printf(" %s=%ld,%ld,%ld,%ld", name, inner->left - outer->left, inner->top - outer->top, outer->right - inner->right, outer->bottom - inner->bottom);
}

static void frame(const char *name, HWND hwnd)
{
    RECT window, client, dwm;
    MONITORINFO mi = {sizeof(mi)};
    HRESULT hr;

    GetWindowRect(hwnd, &window);
    GetClientRect(hwnd, &client);
    MapWindowPoints(hwnd, 0, (POINT *)&client, 2);
    GetMonitorInfoA(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    printf("  %-10s", name);
    insets("client", &window, &client);
    if (IsZoomed(hwnd)) insets("work", &window, &mi.rcWork);
    hr = pDwmGetWindowAttribute ? pDwmGetWindowAttribute(hwnd, 9 /* DWMWA_EXTENDED_FRAME_BOUNDS */, &dwm, sizeof(dwm)) : E_NOTIMPL;
    if (hr) printf(" bounds=%08lx", hr);
    else insets("bounds", &window, &dwm);
    printf("\n");
}

static void hits(HWND hwnd)
{
    static const int at[] = {0, 3, 4, 7, 8, 9};
    LRESULT result;
    RECT r;
    int side, i;

    GetWindowRect(hwnd, &r);
    for (side = 0; side < 4; side++)
    {
        printf("  %s:", side == 0 ? "left" : side == 1 ? "top" : side == 2 ? "right" : "bottom");
        for (i = 0; i < 6; i++)
        {
            int x = side == 0 ? r.left + at[i] : side == 2 ? r.right - 1 - at[i] : (r.left + r.right) / 2;
            int y = side == 1 ? r.top + at[i] : side == 3 ? r.bottom - 1 - at[i] : (r.top + r.bottom) / 2;
            BOOL handled;

            result = 0;
            handled = pDwmDefWindowProc && pDwmDefWindowProc(hwnd, WM_NCHITTEST, 0, MAKELPARAM(x, y), &result);
            printf(" %d=%d", at[i], (int)SendMessageA(hwnd, WM_NCHITTEST, 0, MAKELPARAM(x, y)));
            if (handled) printf("(dwm %d)", (int)result);
        }
    }
    printf("\n");
}

static BOOL own_frame;
static int padding; /* the frame of the last kind of window: iPaddedBorderWidth left, right and below */

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (own_frame && msg == WM_NCCALCSIZE && wp)
    {
        RECT *rect = ((NCCALCSIZE_PARAMS *)lp)->rgrc;
        rect->left += padding;
        rect->right -= padding;
        rect->bottom -= padding;
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int main(void)
{
    static const struct { int index; const char *name; } metrics[] =
    {
        {SM_CXFRAME, "CXFRAME"}, {SM_CYFRAME, "CYFRAME"}, {92, "CXPADDEDBORDER"}, {SM_CXDLGFRAME, "CXFIXEDFRAME"}, {SM_CXBORDER, "CXBORDER"}, {SM_CXEDGE, "CXEDGE"},
        {SM_CYCAPTION, "CYCAPTION"}, {SM_CYSIZE, "CYSIZE"}, {SM_CXMAXIMIZED, "CXMAXIMIZED"}, {SM_CYMAXIMIZED, "CYMAXIMIZED"}, {SM_CXSCREEN, "CXSCREEN"}, {SM_CYSCREEN, "CYSCREEN"},
    };
    static const DWORD styles[] = {WS_OVERLAPPEDWINDOW, WS_THICKFRAME, WS_POPUP | WS_THICKFRAME | WS_CAPTION, WS_POPUP | WS_CAPTION, WS_POPUP | WS_BORDER};
    HMODULE dwm = LoadLibraryA("dwmapi.dll"), ux = LoadLibraryA("uxtheme.dll");
    WNDCLASSA wc = {0, proc, 0, 0, GetModuleHandleA(NULL), 0, LoadCursorA(0, (const char *)IDC_ARROW), (HBRUSH)(COLOR_WINDOW + 1), 0, "frame-state"};
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)((char *)GetModuleHandleA(NULL) + ((IMAGE_DOS_HEADER *)GetModuleHandleA(NULL))->e_lfanew);
    NONCLIENTMETRICSA ncm = {sizeof(ncm)};
    APPBARDATA bar = {sizeof(bar)};
    MINMAXINFO mmi = {{0}};
    DWORD color = 0;
    BOOL value = -1, opaque = -1;
    HRESULT hr;
    RECT r;
    UINT i;
    int padded;

    pDwmGetWindowAttribute = (void *)GetProcAddress(dwm, "DwmGetWindowAttribute");
    pDwmIsCompositionEnabled = (void *)GetProcAddress(dwm, "DwmIsCompositionEnabled");
    pDwmGetColorizationColor = (void *)GetProcAddress(dwm, "DwmGetColorizationColor");
    pDwmExtendFrameIntoClientArea = (void *)GetProcAddress(dwm, "DwmExtendFrameIntoClientArea");
    pDwmDefWindowProc = (void *)GetProcAddress(dwm, "DwmDefWindowProc");
    pIsCompositionActive = (void *)GetProcAddress(ux, "IsCompositionActive");
    pIsAppThemed = (void *)GetProcAddress(ux, "IsAppThemed");
    pIsThemeActive = (void *)GetProcAddress(ux, "IsThemeActive");
    pSystemParametersInfoForDpi = (void *)GetProcAddress(GetModuleHandleA("user32.dll"), "SystemParametersInfoForDpi");
    pGetSystemMetricsForDpi = (void *)GetProcAddress(GetModuleHandleA("user32.dll"), "GetSystemMetricsForDpi");
    SetProcessDPIAware();

    printf("subsystem %u.%u, dpi %d\n", nt->OptionalHeader.MajorSubsystemVersion, nt->OptionalHeader.MinorSubsystemVersion, GetDeviceCaps(GetDC(0), LOGPIXELSX));
    for (i = 0; i < ARRAYSIZE(metrics); i++) printf(" %s=%d", metrics[i].name, GetSystemMetrics(metrics[i].index));
    SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    printf("\n iBorderWidth=%d iPaddedBorderWidth=%d iCaptionHeight=%d\n", ncm.iBorderWidth, ncm.iPaddedBorderWidth, ncm.iCaptionHeight);
    padded = ncm.iPaddedBorderWidth;
    ncm.cbSize = sizeof(ncm) - sizeof(int);
    ncm.iPaddedBorderWidth = 0xcccc;
    if (SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0)) printf(" without the last field: iBorderWidth=%d iPaddedBorderWidth=%x\n", ncm.iBorderWidth, ncm.iPaddedBorderWidth);
    for (i = 96; i <= 192; i += 48)
    {
        NONCLIENTMETRICSW ncmw = {sizeof(ncmw)};
        if (pSystemParametersInfoForDpi && pGetSystemMetricsForDpi && pSystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncmw), &ncmw, 0, i))
            printf(" for dpi %u: iBorderWidth=%d iPaddedBorderWidth=%d CXFRAME=%d CXPADDEDBORDER=%d CXFIXEDFRAME=%d\n", i, ncmw.iBorderWidth, ncmw.iPaddedBorderWidth,
                   pGetSystemMetricsForDpi(SM_CXFRAME, i), pGetSystemMetricsForDpi(92, i), pGetSystemMetricsForDpi(SM_CXDLGFRAME, i));
    }
    printf(" CXFULLSCREEN=%d CXMIN=%d CYMIN=%d CXMAXTRACK=%d CYMAXTRACK=%d CXVIRTUALSCREEN=%d\n", GetSystemMetrics(SM_CXFULLSCREEN), GetSystemMetrics(SM_CXMIN), GetSystemMetrics(SM_CYMIN),
           GetSystemMetrics(SM_CXMAXTRACK), GetSystemMetrics(SM_CYMAXTRACK), GetSystemMetrics(SM_CXVIRTUALSCREEN));
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &r, 0);
    printf(" work area %ld,%ld,%ld,%ld\n", r.left, r.top, r.right, r.bottom);
    for (i = 0; i < ARRAYSIZE(styles); i++)
    {
        SetRect(&r, 0, 0, 0, 0);
        AdjustWindowRectEx(&r, styles[i], FALSE, 0);
        printf(" AdjustWindowRectEx %08lx %ld,%ld,%ld,%ld\n", styles[i], r.left, r.top, r.right, r.bottom);
    }

    SetLastError(0xdeadbeef);
    if (pIsCompositionActive) { value = pIsCompositionActive(); printf(" IsCompositionActive=%d error %lx\n", value, GetLastError()); }
    if (pDwmIsCompositionEnabled) { hr = pDwmIsCompositionEnabled(&value); printf(" DwmIsCompositionEnabled=%08lx %d\n", hr, value); }
    if (pDwmGetColorizationColor) { hr = pDwmGetColorizationColor(&color, &opaque); printf(" DwmGetColorizationColor=%08lx opaque %d\n", hr, opaque); }
    if (pIsThemeActive && pIsAppThemed) printf(" IsThemeActive=%d IsAppThemed=%d\n", pIsThemeActive(), pIsAppThemed());

    SetLastError(0xdeadbeef);
    printf(" ABM_GETSTATE=%x\n", (UINT)SHAppBarMessage(ABM_GETSTATE, &bar));
    for (i = 0; i < 4; i++)
    {
        bar.uEdge = i;
        printf(" ABM_GETAUTOHIDEBAR edge %u: %s\n", i, SHAppBarMessage(ABM_GETAUTOHIDEBAR, &bar) ? "a window" : "0");
    }
    memset(&bar, 0, sizeof(bar));
    bar.cbSize = sizeof(bar);
    i = SHAppBarMessage(ABM_GETTASKBARPOS, &bar);
    printf(" ABM_GETTASKBARPOS=%u edge %u rect %ld,%ld,%ld,%ld window %s, Shell_TrayWnd %s\n", i, bar.uEdge, bar.rc.left, bar.rc.top, bar.rc.right, bar.rc.bottom,
           bar.hWnd ? "yes" : "no", FindWindowA("Shell_TrayWnd", NULL) ? "yes" : "no");

    RegisterClassA(&wc);
    for (i = 0; i < 5; i++)
    {
        static const char *names[] = {"thick frame and caption", "the client is the whole window", "the same, frame extended by 1", "popup with a thick frame", "iPaddedBorderWidth left, right and below, nothing above"};
        HWND hwnd = CreateWindowA("frame-state", "frame-state", i == 3 ? WS_POPUP | WS_THICKFRAME : WS_OVERLAPPEDWINDOW, 100, 100, 600, 400, 0, 0, 0, 0);
        int margins[4] = {1, 1, 1, 1};

        printf("%s\n", names[i]);
        own_frame = i == 1 || i == 2 || i == 4;
        padding = i == 4 ? padded : 0;
        if (i == 2 && pDwmExtendFrameIntoClientArea) pDwmExtendFrameIntoClientArea(hwnd, margins);
        SetWindowPos(hwnd, 0, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
        ShowWindow(hwnd, SW_SHOW);
        pump(400);
        frame("restored", hwnd);
        hits(hwnd);
        SendMessageA(hwnd, WM_GETMINMAXINFO, 0, (LPARAM)&mmi);
        printf("  max size %ld,%ld position %ld,%ld track %ld,%ld to %ld,%ld\n", mmi.ptMaxSize.x, mmi.ptMaxSize.y, mmi.ptMaxPosition.x, mmi.ptMaxPosition.y,
               mmi.ptMinTrackSize.x, mmi.ptMinTrackSize.y, mmi.ptMaxTrackSize.x, mmi.ptMaxTrackSize.y);
        ShowWindow(hwnd, SW_MAXIMIZE);
        pump(400);
        frame("maximized", hwnd);
        DestroyWindow(hwnd);
        own_frame = FALSE;
        pump(100);
    }
    printf("measured\n");
    return 0;
}
