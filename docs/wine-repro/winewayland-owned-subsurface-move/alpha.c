/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Separate bitmap alpha handling from a move without another upload. */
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
    } while (GetTickCount() - start < 1800);
}

static void sample(const char *phase, HWND list, HWND strip, HWND edit)
{
    RECT r, s;
    HDC dc;

    pump();
    GetWindowRect(strip, &s);
    GetWindowRect(list, &r);
    dc = GetDC(NULL);
    printf("phase=%s bottom_delta=%ld active_strip=%d focus_edit=%d bgr_left_right=%08lx,%08lx above_below=%08lx,%08lx\n",
           phase, r.bottom - s.top, GetActiveWindow() == strip, GetFocus() == edit,
           GetPixel(dc, r.left + 40, r.top + 24), GetPixel(dc, r.left + 240, r.top + 24),
           GetPixel(dc, s.left + 40, s.top - 120), GetPixel(dc, s.left + 40, s.top + 60));
    ReleaseDC(NULL, dc);
    fflush(stdout);
}

int main(void)
{
    DWORD style = WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    HWND root, strip, edit, list;
    HDC dc;
    HBITMAP image, prev;
    POINT src = {0, 0}, pos;
    SIZE size = {320, 160};
    RECT r;
    BITMAPINFO info = {0};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, 0};
    DWORD *pixels;
    void *bits;
    int i;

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
    pos.y = r.top - 48;
    list = CreateWindowExA(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, "STATIC", "",
                           style, pos.x, pos.y, size.cx, size.cy, strip, NULL, NULL, NULL);
    dc = CreateCompatibleDC(NULL);
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = size.cx;
    info.bmiHeader.biHeight = -size.cy;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    image = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!list || !dc || !image) return 3;
    prev = SelectObject(dc, image);
    if (!prev) return 4;
    pixels = bits;
    /* Same RGB, different high bytes. No AC_SRC_ALPHA for this upload. */
    for (i = 0; i < size.cx * size.cy; ++i)
        pixels[i] = i % size.cx < 160 ? 0x0000c850 : 0xff00c850;
    ShowWindow(list, SW_SHOWNOACTIVATE);
    if (!UpdateLayeredWindow(list, NULL, &pos, &size, dc, &src, 0, &blend, ULW_ALPHA)) return 5;
    sample("split", list, strip, edit);
    GdiFlush();
    for (i = 0; i < size.cx * size.cy; ++i) pixels[i] = 0xff00c850;
    blend.AlphaFormat = AC_SRC_ALPHA;
    if (!UpdateLayeredWindow(list, NULL, &pos, &size, dc, &src, 0, &blend, ULW_ALPHA)) return 6;
    sample("opaque", list, strip, edit);
    if (!SetWindowPos(list, NULL, r.left, r.top - size.cy, 0, 0,
                      SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE)) return 7;
    sample("move-quiet", list, strip, edit);
    SelectObject(dc, prev);
    DeleteObject(image);
    DeleteDC(dc);
    DestroyWindow(root);
    puts("measurement=complete samples=3 uploads=2");
    return 0;
}
