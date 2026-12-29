/* Menus and the small window below them, in twenty ways. popup-place.exe [FROM [TO]], letters. AI-assisted (Claude), original code; LGPL-2.1-or-later.
   main covers the screen, popup (green, 100x300) has to be at 1000,440, anchor (red, 20x20) at 1000,740.
   j to o: the anchor is 1x1 with the style that AutoCAD's has, 0x16080000. Windows adds a caption to such a window when it is
   created, so the program must have taken it away afterwards.
   p to t: the anchor has an owner that is never shown, as WPF does it for a window without a taskbar button. */
#include <windows.h>
#include <stdio.h>
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND)
    {
        RECT r;
        GetClientRect(h, &r);
        HBRUSH b = CreateSolidBrush((COLORREF)GetWindowLongPtrA(h, GWLP_USERDATA));
        FillRect((HDC)w, &r, b);
        DeleteObject(b);
        return 1;
    }
    return DefWindowProcA(h, m, w, l);
}
static HWND mk(DWORD ex, DWORD st, int x, int y, int w, int h, HWND o, COLORREF c, const char *n)
{
    HWND r = CreateWindowExA(ex, "pa", n, st, x, y, w, h, o, 0, 0, 0);
    SetWindowLongPtrA(r, GWLP_USERDATA, c);
    return r;
}
static void pump(DWORD ms)
{
    DWORD e = GetTickCount() + ms;
    MSG m;
    while ((int)(e - GetTickCount()) > 0)
    {
        while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
        Sleep(5);
    }
}
int main(int c, char **v)
{
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = proc;
    wc.lpszClassName = "pa";
    wc.hCursor = LoadCursorA(0, (char *)IDC_ARROW);
    RegisterClassA(&wc);
    HWND M = mk(0, WS_OVERLAPPEDWINDOW, 50, 50, 600, 400, 0, RGB(0, 0, 160), "main"), T, P;
    ShowWindow(M, SW_MAXIMIZE);
    SetForegroundWindow(M);
    pump(1500);
    DWORD tool = WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
    int k;
    HWND H = mk(0, WS_OVERLAPPEDWINDOW, 0, 0, 300, 200, 0, 0, "hidden");
    for (k = c > 1 ? v[1][0] : 'a'; k <= (c > 2 ? v[2][0] : 't'); k++)
    {
        T = P = 0;
#define A(o, sw) (T = mk(tool, WS_POPUP, 1000, 740, 20, 20, o, RGB(255, 0, 0), "t"), ShowWindow(T, sw), pump(300))
#define B(o) (P = mk(tool, WS_POPUP, 1000, 440, 100, 300, o, RGB(0, 255, 0), "p"), ShowWindow(P, SW_SHOWNA))
        switch (k)
        {
        case 'a':
            A(0, SW_SHOWNA);
            B(T);
            break;
        case 'b':
            A(0, SW_SHOW);
            B(T);
            break;
        case 'c':
            A(M, SW_SHOWNA);
            B(T);
            break;
        case 'd':
            T = mk(tool, WS_POPUP, 1000, 740, 20, 20, 0, RGB(255, 0, 0), "t");
            B(T);
            break;
        case 'e':
            P = mk(tool, WS_POPUP, 1000, 440, 100, 300, 0, RGB(0, 255, 0), "p");
            ShowWindow(P, SW_SHOW);
            break;
        case 'f':
            B(0);
            break;
        case 'g':
            P = mk(tool, WS_POPUP, 0, 0, 1, 1, 0, RGB(0, 255, 0), "p");
            ShowWindow(P, SW_SHOWNA);
            pump(200);
            SetWindowPos(P, 0, 1000, 440, 100, 300, SWP_NOACTIVATE | SWP_NOZORDER);
            break;
        case 'h':
            P = mk(tool, WS_POPUP, 1000, -50, 100, 300, 0, RGB(0, 255, 0), "p");
            ShowWindow(P, SW_SHOWNA);
            break;
        case 'i':
            P = mk(tool, WS_POPUP, 1000, 440, 100, 300, 0, RGB(0, 255, 0), "p");
            ShowWindow(P, SW_SHOWNA);
            pump(200);
            SetForegroundWindow(P);
            break;
#define C(o, st) (T = mk(0, WS_SYSMENU | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | (st), 1000, 740, 1, 1, o, RGB(255, 0, 0), "t"))
#define BARE() (SetWindowLongA(T, GWL_STYLE, GetWindowLongA(T, GWL_STYLE) & ~WS_CAPTION), \
                SetWindowPos(T, 0, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED), \
                SetWindowPos(T, 0, 1000, 740, 1, 1, SWP_NOZORDER | SWP_NOACTIVATE), pump(300))
        case 'j':
            C(0, 0);
            BARE();
            ShowWindow(T, SW_SHOW);
            pump(300);
            B(T);
            break;
        case 'k':
            C(0, 0);
            BARE();
            ShowWindow(T, SW_SHOWNA);
            pump(300);
            B(T);
            break;
        case 'l':
            C(0, WS_VISIBLE);
            BARE();
            B(T);
            break;
        case 'm':
            C(0, WS_VISIBLE);
            BARE();
            SetForegroundWindow(M);
            pump(300);
            B(T);
            break;
        case 'n':
            C(M, WS_VISIBLE);
            BARE();
            B(T);
            break;
        case 'o':
            C(0, 0);
            BARE();
            ShowWindow(T, SW_SHOWNA);
            pump(300);
            P = mk(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, WS_POPUP, 1000, 440, 100, 300, T, RGB(0, 255, 0), "p");
            ShowWindow(P, SW_SHOW);
            break;
        case 'p': /* activated */
            C(H, 0);
            BARE();
            ShowWindow(T, SW_SHOW);
            pump(300);
            B(T);
            break;
        case 'q': /* not activated */
            A(H, SW_SHOWNA);
            B(T);
            break;
        case 'r': /* both are moved there from another place */
            T = mk(tool, WS_POPUP, 300, 300, 20, 20, H, RGB(255, 0, 0), "t");
            ShowWindow(T, SW_SHOW);
            pump(300);
            P = mk(tool, WS_POPUP, 300, 50, 100, 300, T, RGB(0, 255, 0), "p");
            ShowWindow(P, SW_SHOWNA);
            pump(300);
            SetWindowPos(T, 0, 1000, 740, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            SetWindowPos(P, 0, 1000, 440, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            break;
        case 's': /* the window below is hidden, the anchor has to stay. Where is up to the compositor then */
        case 't': /* and it comes back */
            A(H, SW_SHOW);
            ShowWindow(M, SW_HIDE);
            pump(600);
            if (k == 's') break;
            ShowWindow(M, SW_SHOWNA);
            break;
        }
        pump(900);
        printf("%c\n", k);
        fflush(stdout);
        pump(900);
        if (P)
            DestroyWindow(P);
        if (T)
            DestroyWindow(T);
        if (!IsWindowVisible(M))
            ShowWindow(M, SW_SHOWMAXIMIZED);
        SetForegroundWindow(M);
        pump(300);
    }
    return 0;
}
