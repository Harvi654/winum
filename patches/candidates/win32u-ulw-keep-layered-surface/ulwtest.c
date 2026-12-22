#include <windows.h>
#include <stdio.h>
static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_PAINT) { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
        HBRUSH b = CreateSolidBrush(RGB(71,81,95)); FillRect(dc, &r, b); DeleteObject(b); EndPaint(h, &ps); return 0; }
    return DefWindowProcW(h, m, w, l);
}
/* kind 0: vertical strip, alpha grows towards the right edge (side=0) or left (side=1); kind 1: horizontal */
static HWND shadow(HWND owner, int x, int y, int w, int ht, int vertical, int rev)
{
    HWND h = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW, L"ulwshadow", L"", WS_POPUP | WS_CLIPSIBLINGS | WS_SYSMENU,
                             x, y, w, ht, owner, 0, 0, 0);
    BITMAPINFO bi = {0}; UINT *bits;
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -ht;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    HDC mem = CreateCompatibleDC(0);
    HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, (void **)&bits, 0, 0);
    SelectObject(mem, bmp);
    for (int yy = 0; yy < ht; yy++) for (int xx = 0; xx < w; xx++) {
        int pos = vertical ? xx : yy, n = vertical ? w : ht;
        if (rev) pos = n - 1 - pos;
        UINT a = 20 + 100 * pos / (n > 1 ? n - 1 : 1);
        bits[yy * w + xx] = a << 24; /* premultiplied black */
    }
    POINT src = {0, 0}, dst = {x, y}; SIZE sz = {w, ht};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    BOOL ok = UpdateLayeredWindow(h, 0, &dst, &sz, mem, &src, 0, &bf, ULW_ALPHA);
    printf("ulw %dx%d ok=%d\n", w, ht, ok);
    ShowWindow(h, SW_SHOWNOACTIVATE);
    dst.x += 1; SetWindowPos(h, 0, dst.x, dst.y, 0, 0, SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    dst.x -= 1; ok = UpdateLayeredWindow(h, 0, &dst, &sz, mem, &src, 0, &bf, ULW_ALPHA);
    printf("ulw2 ok=%d\n", ok);
    return h;
}
static void pump(DWORD ms){ MSG msg; DWORD end = GetTickCount() + ms; while (GetTickCount() < end) { while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); } Sleep(10); } }
int main(int argc, char **argv)
{
    if (argc > 2) SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    setvbuf(stdout, 0, _IONBF, 0);
    WNDCLASSW wc = {0}; wc.lpfnWndProc = wp; wc.lpszClassName = L"ulwpanel"; wc.hCursor = LoadCursor(0, IDC_ARROW);
    RegisterClassW(&wc); wc.lpszClassName = L"ulwshadow"; wc.lpfnWndProc = DefWindowProcW; RegisterClassW(&wc);
    int X = 300, Y = 300, W = 268, H = 336;
    HWND main = CreateWindowExW(0, L"ulwpanel", L"ulwtest", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 800, 700, 0, 0, 0, 0);
    HWND panel = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW, L"ulwpanel", L"panel", WS_POPUP | WS_CLIPSIBLINGS,
                                 X, Y, W, H, main, 0, 0, 0);
    SetLayeredWindowAttributes(panel, 0, 255, LWA_ALPHA);
    ShowWindow(panel, SW_SHOWNOACTIVATE);
    pump(1500);
    shadow(panel, X - 5, Y + 1, 6, H - 2, 1, 0);       /* left */
    shadow(panel, X + W, Y + 1, 6, H - 2, 1, 1);       /* right */
    shadow(panel, X - 5, Y - 6, W + 10, 7, 0, 0);      /* top */
    shadow(panel, X - 5, Y + H, W + 10, 7, 0, 1);      /* bottom */
    /* wide vertical strip for comparison */
    shadow(main, 200, 150, 40, 300, 1, 0);
    pump(1500);
    if (argc > 3) { HWND l = shadow(panel, X - 60, Y, 6, 300, 1, 0); pump(800);
        SetWindowPos(l, 0, 0, 0, 6, 450, SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE); printf("resized\n"); }
    MSG msg; DWORD end = GetTickCount() + (argc > 1 ? atoi(argv[1]) : 40) * 1000;
    while (GetTickCount() < end) { while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); } Sleep(10); }
    return 0;
}
