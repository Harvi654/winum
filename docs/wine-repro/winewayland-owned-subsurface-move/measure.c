/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Measure a layered suggestion list moving without a new bitmap. */
#include <windows.h>
#include <stdio.h>

static void pump(void)
{
    DWORD start = GetTickCount();
    MSG msg;

    do
    {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        Sleep(5);
    } while (GetTickCount() - start < 800);
}

static void sample(const char *phase, HWND list, HWND strip, HWND edit)
{
    RECT r, s;
    HDC dc;
    POINT above, below;

    pump();
    GetWindowRect(strip, &s);
    GetWindowRect(list, &r);
    above.x = below.x = s.left + 40;
    above.y = s.top - 120;
    below.y = s.top + 60;
    dc = GetDC(NULL);
    printf("phase=%s bottom_delta=%ld hit_above=%d hit_below=%d active_strip=%d focus_edit=%d bgr=%08lx,%08lx\n",
           phase, r.bottom - s.top, WindowFromPoint(above) == list, WindowFromPoint(below) == list,
           GetActiveWindow() == strip, GetFocus() == edit,
           GetPixel(dc, above.x, above.y), GetPixel(dc, below.x, below.y));
    ReleaseDC(NULL, dc);
    fflush(stdout);
}

int main(void)
{
    DWORD style = WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    HWND root, strip, edit, list;
    HDC dc;
    HDC screen;
    HBITMAP image, prev;
    POINT src = {0, 0}, pos;
    SIZE size = {320, 48};
    RECT r, fill = {0, 0, 320, 160};
    HBRUSH brush;
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, 0};

    SetProcessDPIAware();
    root = CreateWindowA("STATIC", "", WS_OVERLAPPEDWINDOW | WS_VISIBLE | SS_BLACKRECT,
                         48, 48, 640, 480, NULL, NULL, NULL, NULL);
    strip = CreateWindowA("STATIC", "", style | WS_VISIBLE | SS_WHITERECT,
                          120, 352, 480, 36, root, NULL, NULL, NULL);
    edit = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE, 0, 0, 400, 30, strip, NULL, NULL, NULL);
    if (!root || !strip || !edit) return 1;
    SetActiveWindow(strip);
    SetFocus(edit);
    pump();
    if (!GetWindowRect(strip, &r)) return 2;
    pos.x = r.left;
    pos.y = r.top - size.cy;
    list = CreateWindowExA(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, "STATIC", "",
                           style, pos.x, pos.y, size.cx, size.cy, strip, NULL, NULL, NULL);
    dc = CreateCompatibleDC(NULL);
    screen = GetDC(NULL);
    image = CreateCompatibleBitmap(screen, fill.right, fill.bottom);
    ReleaseDC(NULL, screen);
    brush = CreateSolidBrush(RGB(0, 200, 80));
    if (!list || !dc || !image || !brush) return 3;
    prev = SelectObject(dc, image);
    if (!FillRect(dc, &fill, brush)) return 4;
    if (!UpdateLayeredWindow(list, NULL, &pos, &size, dc, &src, 0, &blend, ULW_ALPHA)) return 5;
    ShowWindow(list, SW_SHOWNOACTIVATE);
    sample("short", list, strip, edit);
    size.cy = fill.bottom;
    if (!UpdateLayeredWindow(list, NULL, &pos, &size, dc, &src, 0, &blend, ULW_ALPHA)) return 6;
    sample("grow", list, strip, edit);
    if (!SetWindowPos(list, NULL, r.left, r.top - size.cy, 0, 0,
                      SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE)) return 7;
    sample("move-quiet", list, strip, edit);
    SelectObject(dc, prev);
    DeleteObject(image);
    DeleteObject(brush);
    DeleteDC(dc);
    DestroyWindow(root);
    puts("measurement=complete samples=3 uploads=2");
    return 0;
}
