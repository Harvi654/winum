/*
 * MEASURE / reproducer: a hidden top-level window made visible through its
 * style (WM_SETREDRAW TRUE, or SetWindowLong GWL_STYLE |= WS_VISIBLE).
 * Does the system invalidate it and its children, and is WM_PAINT delivered?
 *
 * Prints one line per value; run on Windows (expected values) and on Wine.
 * With "hold" as argument the last case stays on screen for 15 s.
 *
 * Written for winum (AI-assisted, original code), LGPL-2.1-or-later.
 */
#include <windows.h>
#include <stdio.h>

static int paints_top, paints_child, erase_top, ncpaint_top;
static HWND top_hwnd;

static LRESULT CALLBACK wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    PAINTSTRUCT ps;
    switch (msg)
    {
    case WM_PAINT:
        if (hwnd == top_hwnd) paints_top++; else paints_child++;
        BeginPaint(hwnd, &ps);
        FillRect(ps.hdc, &ps.rcPaint, GetStockObject(hwnd == top_hwnd ? GRAY_BRUSH : BLACK_BRUSH));
        EndPaint(hwnd, &ps);
        return 0;
    case WM_ERASEBKGND:
        if (hwnd == top_hwnd) erase_top++;
        break;
    case WM_NCPAINT:
        if (hwnd == top_hwnd) ncpaint_top++;
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void pump(DWORD ms)
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        MsgWaitForMultipleObjects(0, NULL, FALSE, 20, QS_ALLINPUT);
    }
}

/* how: 0 = WM_SETREDRAW FALSE then TRUE, 1 = WM_SETREDRAW TRUE only,
 *      2 = SetWindowLong(GWL_STYLE) | WS_VISIBLE, 3 = visible window, WM_SETREDRAW FALSE then TRUE */
static void run_case(int how, DWORD style, const char *name, BOOL hold)
{
    HWND child;
    RECT r;
    BOOL upd_top, upd_child;

    top_hwnd = CreateWindowExW(0, L"setredraw_measure", L"setredraw measure", style | (how == 3 ? WS_VISIBLE : 0),
                               100, 100, 300, 200, 0, 0, GetModuleHandleW(NULL), NULL);
    child = CreateWindowExW(0, L"setredraw_measure", L"child", WS_CHILD | WS_VISIBLE,
                            20, 20, 100, 60, top_hwnd, 0, GetModuleHandleW(NULL), NULL);
    pump(300);
    paints_top = paints_child = erase_top = ncpaint_top = 0;

    if (how == 0 || how == 3) SendMessageW(top_hwnd, WM_SETREDRAW, FALSE, 0);
    if (how <= 1 || how == 3) SendMessageW(top_hwnd, WM_SETREDRAW, TRUE, 0);
    if (how == 2) SetWindowLongW(top_hwnd, GWL_STYLE, GetWindowLongW(top_hwnd, GWL_STYLE) | WS_VISIBLE);

    upd_top = GetUpdateRect(top_hwnd, &r, FALSE);
    printf("%s: visible %d style_visible %d\n", name, IsWindowVisible(top_hwnd),
           !!(GetWindowLongW(top_hwnd, GWL_STYLE) & WS_VISIBLE));
    printf("%s: top update rect %d (%ld,%ld)-(%ld,%ld)\n", name, upd_top, r.left, r.top, r.right, r.bottom);
    upd_child = GetUpdateRect(child, &r, FALSE);
    printf("%s: child update rect %d (%ld,%ld)-(%ld,%ld)\n", name, upd_child, r.left, r.top, r.right, r.bottom);
    printf("%s: messages before pump: paint top %d child %d erase %d ncpaint %d\n", name,
           paints_top, paints_child, erase_top, ncpaint_top);
    pump(500);
    printf("%s: after pump: paint top %d child %d erase %d ncpaint %d\n", name,
           paints_top, paints_child, erase_top, ncpaint_top);
    if (hold) pump(15000);
    DestroyWindow(top_hwnd);
}

int wmain(int argc, WCHAR **argv)
{
    WNDCLASSW cls = {0};
    BOOL hold = argc > 1 && !wcscmp(argv[1], L"hold");

    cls.lpfnWndProc = wndproc;
    cls.hInstance = GetModuleHandleW(NULL);
    cls.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW);
    cls.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    cls.lpszClassName = L"setredraw_measure";
    RegisterClassW(&cls);

    run_case(0, WS_OVERLAPPEDWINDOW, "overlapped setredraw false+true", FALSE);
    run_case(1, WS_OVERLAPPEDWINDOW, "overlapped setredraw true", FALSE);
    run_case(2, WS_OVERLAPPEDWINDOW, "overlapped setwindowlong visible", FALSE);
    run_case(3, WS_OVERLAPPEDWINDOW, "visible overlapped setredraw false+true", FALSE);
    run_case(0, WS_POPUP | WS_CAPTION | WS_SYSMENU, "popup setredraw false+true", hold);
    return 0;
}
