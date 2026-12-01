/* Original, AI-assisted (Codex), LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static const COLORREF green = RGB(30, 180, 90);
static const COLORREF red = RGB(210, 45, 70);
static unsigned int paints, erases;

static LRESULT CALLBACK paint_window(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    BOOL leaf = GetWindowLongPtrW(hwnd, GWLP_USERDATA) != 0;
    PAINTSTRUCT ps;
    RECT rect;
    HBRUSH brush;
    HDC dc;

    if (msg == WM_ERASEBKGND)
    {
        if (leaf) ++erases;
        return 1;
    }
    if (msg != WM_PAINT) return DefWindowProcW(hwnd, msg, wp, lp);
    if (leaf) ++paints;
    dc = BeginPaint(hwnd, &ps);
    if (dc && GetClientRect(hwnd, &rect))
    {
        if (!(brush = CreateSolidBrush(leaf ? red : green))) exit(2);
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
    }
    EndPaint(hwnd, &ps);
    return 0;
}

static void pump(void)
{
    MSG msg;
    for (unsigned int i = 0; i < 10; ++i)
    {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
            DispatchMessageW(&msg);
        Sleep(10);
    }
    GdiFlush();
}

static HWND make_window(HINSTANCE inst, const WCHAR *cls, DWORD style, HWND parent)
{
    HWND hwnd = CreateWindowExW(0, cls, L"Hidden ancestor paint measure", style,
                                parent ? 0 : 80, parent ? 0 : 80, 250, 190,
                                parent, NULL, inst, NULL);
    if (!hwnd) exit(2);
    return hwnd;
}

static COLORREF screen_pixel(HWND hwnd)
{
    POINT pt = {40, 40};
    HDC dc;
    COLORREF color;
    if (!ClientToScreen(hwnd, &pt) || !(dc = GetDC(NULL))) exit(2);
    color = GetPixel(dc, pt.x, pt.y);
    ReleaseDC(NULL, dc);
    return color;
}

static void snapshot(HWND leaf, const char *step)
{
    RECT clip = {0}, update = {0};
    HRGN region = CreateRectRgn(0, 0, 0, 0);
    HDC dc;
    BOOL pending;
    int update_type, clip_type;

    if (!region || !(dc = GetDC(leaf))) exit(2);
    clip_type = GetClipBox(dc, &clip);
    GdiFlush();
    ReleaseDC(leaf, dc);
    update_type = GetUpdateRgn(leaf, region, FALSE);
    pending = GetUpdateRect(leaf, &update, FALSE);
    printf("step=%s visible=%d own_style_visible=%d update=%d rgn=%d rect=%ld,%ld,%ld,%ld "
           "clip=%d clip_rect=%ld,%ld,%ld,%ld paint=%u erase=%u pixel=%06lx\n",
           step, IsWindowVisible(leaf), !!(GetWindowLongW(leaf, GWL_STYLE) & WS_VISIBLE),
           pending, update_type, update.left, update.top, update.right, update.bottom,
           clip_type, clip.left, clip.top, clip.right, clip.bottom,
           paints, erases, screen_pixel(leaf));
    DeleteObject(region);
}

static int measure(HINSTANCE inst, BOOL parent_dc, BOOL nested)
{
    HWND frame = make_window(inst, L"paint-measure", WS_OVERLAPPEDWINDOW, NULL);
    HWND select = make_window(inst, L"paint-measure", WS_CHILD | WS_VISIBLE, frame);
    HWND table = make_window(inst, L"paint-measure", WS_CHILD | WS_VISIBLE, frame);
    HWND host = nested ? make_window(inst, L"paint-measure", WS_CHILD | WS_VISIBLE, table) : table;
    HWND leaf = make_window(inst, parent_dc ? L"paint-measure-parentdc" : L"paint-measure",
                            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, host);
    BOOL redrawn;
    int error = 0;

    SetWindowLongPtrW(leaf, GWLP_USERDATA, 1);
    SetWindowPos(table, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    ShowWindow(frame, SW_SHOW);
    SetWindowPos(frame, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    pump();
    RedrawWindow(leaf, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    pump();
    printf("case parent_dc=%d nested=%d\n", parent_dc, nested);
    snapshot(leaf, "visible-control");
    if (screen_pixel(leaf) != red) error = 2;

    ShowWindow(table, SW_HIDE);
    RedrawWindow(select, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    pump();
    paints = erases = 0;
    snapshot(leaf, "hidden-control");
    if (screen_pixel(leaf) != green) error = 2;

    redrawn = RedrawWindow(leaf, NULL, NULL, RDW_INVALIDATE | RDW_ERASE);
    printf("redraw=%d\n", redrawn);
    snapshot(leaf, "hidden-invalidated");
    UpdateWindow(leaf);
    snapshot(leaf, "hidden-update-window");
    SendMessageW(leaf, WM_PAINT, 0, 0);
    GdiFlush();
    snapshot(leaf, "hidden-explicit-paint");
    DestroyWindow(frame);
    pump();
    return error;
}

int main(void)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW cls = {0};
    int error = 0;

    SetProcessDPIAware();
    cls.hInstance = inst;
    cls.lpfnWndProc = paint_window;
    cls.lpszClassName = L"paint-measure";
    if (!RegisterClassW(&cls)) return 2;
    cls.style = CS_PARENTDC;
    cls.lpszClassName = L"paint-measure-parentdc";
    if (!RegisterClassW(&cls)) return 2;
    printf("measure hidden-ancestor-paint bits=%u\n", (unsigned int)(8 * sizeof(void *)));
    for (int parent_dc = 0; parent_dc <= 1; ++parent_dc)
        for (int nested = 0; nested <= 1; ++nested)
            error |= measure(inst, parent_dc, nested);
    printf("result controls=%s\n", error ? "inconclusive" : "valid");
    return error;
}
