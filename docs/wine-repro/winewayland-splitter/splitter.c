/* A border between two panes that is dragged with the mouse, in six ways. AI-assisted (Claude), original code;
   LGPL-2.1-or-later. splitter.py moves the mouse, the border goes from 300 to 450. */
#include <windows.h>
#include <stdio.h>
static int X = 300, mode, drag, down, up, moves, curset;
static HWND M, L, D, R, G;
static void lay(void)
{
    RECT r;
    GetClientRect(M, &r);
    if (mode == 3)
    {
        MoveWindow(L, 0, 0, X + 4, r.bottom, TRUE);
        MoveWindow(R, X + 4, 0, r.right - X - 4, r.bottom, TRUE);
        return;
    }
    MoveWindow(L, 0, 0, X - 4, r.bottom, TRUE);
    MoveWindow(R, X + 4, 0, r.right - X - 4, r.bottom, TRUE);
    if (D)
        MoveWindow(D, X - 4, 0, 8, r.bottom, TRUE);
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    POINT p;
    BOOL me = (mode == 0 && h == M) || (D && h == D);
    if (me)
        switch (m)
        {
        case WM_SETCURSOR:
            if (LOWORD(l) == HTCLIENT)
            {
                SetCursor(LoadCursorA(0, (char *)IDC_SIZEWE));
                curset++;
                return 1;
            }
            break;
        case WM_LBUTTONDOWN:
            down++;
            drag = 1;
            SetCapture(h);
            if (mode == 2)
            {
                RECT r;
                GetClientRect(M, &r);
                MapWindowPoints(M, 0, (POINT *)&r, 2);
                ClipCursor(&r);
            }
            if (mode == 4)
            {
                RECT r;
                GetWindowRect(D, &r);
                G = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_LAYERED, "sp", "", WS_POPUP, r.left, r.top, 8,
                                    r.bottom - r.top, M, 0, 0, 0);
                SetLayeredWindowAttributes(G, 0, 128, LWA_ALPHA);
                ShowWindow(G, SW_SHOWNA);
            }
            return 0;
        case WM_MOUSEMOVE:
            if (drag)
            {
                moves++;
                GetCursorPos(&p);
                ScreenToClient(M, &p);
                X = p.x;
                if (G)
                {
                    POINT q = {X - 4, 0};
                    ClientToScreen(M, &q);
                    SetWindowPos(G, 0, q.x, q.y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOZORDER);
                }
                else
                    lay();
            }
            return 0;
        case WM_LBUTTONUP:
            up++;
            drag = 0;
            ReleaseCapture();
            ClipCursor(0);
            if (G)
            {
                DestroyWindow(G);
                G = 0;
                lay();
            }
            return 0;
        }
    if (h == L && m == WM_SIZE && mode == 3)
    {
        RECT r;
        GetWindowRect(L, &r);
        X = r.right - r.left - 4;
        moves++;
    }
    if (m == WM_ERASEBKGND)
    {
        RECT r;
        GetClientRect(h, &r);
        FillRect((HDC)w, &r, (HBRUSH)GetStockObject(h == L ? LTGRAY_BRUSH : h == R ? WHITE_BRUSH : BLACK_BRUSH));
        return 1;
    }
    return DefWindowProcA(h, m, w, l);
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
        Sleep(3);
    }
}
int main(void)
{
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = proc;
    wc.lpszClassName = "sp";
    wc.hCursor = LoadCursorA(0, (char *)IDC_ARROW);
    RegisterClassA(&wc);
    M = CreateWindowA("sp", "m", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 50, 50, 600, 400, 0, 0, 0, 0);
    for (mode = 0; mode < 6; mode++)
    {
        X = 300;
        down = up = moves = curset = 0;
        D = 0;
        L = CreateWindowExA(0, "sp", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | (mode == 3 ? WS_THICKFRAME : 0), 0,
                            0, 10, 10, M, 0, 0, 0);
        R = CreateWindowA(mode == 5 ? "static" : "sp", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 10, 10, M, 0,
                          0, 0);
        if (mode == 1 || mode == 2 || mode == 4 || mode == 5)
            D = CreateWindowA("sp", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 8, 10, M, 0, 0, 0);
        ShowWindow(M, SW_MAXIMIZE);
        SetForegroundWindow(M);
        lay();
        pump(mode ? 300 : 1500);
        {
            POINT p = {X, 300};
            ClientToScreen(M, &p);
            printf("GO %d %ld %ld\n", mode, p.x, p.y);
            fflush(stdout);
        }
        pump(2200);
        printf("mode %d: x=%d down=%d up=%d moves=%d cursor=%d%s\n", mode, X, down, up, moves, curset,
               X > 420 && X < 480 ? "  ok" : "  WRONG");
        fflush(stdout);
        if (GetCapture())
            ReleaseCapture();
        drag = 0;
        if (D)
            DestroyWindow(D);
        DestroyWindow(L);
        DestroyWindow(R);
    }
    return 0;
}
