/* Where the messages of the mouse go while a button is held and the pointer is outside of the window. AI-assisted (Claude),
   original code; LGPL-2.1-or-later. drag-out.py moves the mouse. "drag-out.exe windows" moves it with SendInput.
   Window A is 200x100, B 150x150 is owned by it and lies apart from it. The button goes down in A, with and without SetCapture. */
#include <windows.h>
#include <stdio.h>
static HWND A, B, last;
static int capture, count, lx, ly;
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_LBUTTONDOWN && capture) SetCapture(h);
    if (m == WM_LBUTTONUP) ReleaseCapture();
    if (m == WM_MOUSEMOVE) last = h, lx = (short)LOWORD(l), ly = (short)HIWORD(l), count++;
    if (m == WM_LBUTTONUP) printf(" up:%s", h == A ? "A" : "B");
    return DefWindowProcA(h, m, w, l);
}
static void pump(DWORD ms)
{
    DWORD e = GetTickCount() + ms;
    MSG m;
    while ((int)(e - GetTickCount()) > 0)
    {
        while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
        Sleep(3);
    }
}
static void act(int driven, const char *what, int x, int y)
{
    INPUT i = {INPUT_MOUSE};
    last = 0;
    count = 0;
    if (driven)
    {
        printf("GO %s %d %d\n", what, x, y);
        fflush(stdout);
    }
    else if (!strcmp(what, "move")) SetCursorPos(x, y);
    else
    {
        i.mi.dwFlags = !strcmp(what, "down") ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
        SendInput(1, &i, sizeof(i));
    }
    pump(400);
}
int main(int c, char **v)
{
    static const struct { const char *name; int x, y; } points[] =
        {{"in A", 260, 240}, {"right of A", 450, 240}, {"above A", 260, 150}, {"left of A", 100, 240}, {"in B", 560, 330}, {"in A again", 250, 230}};
    int driven = c < 2, i;
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = proc;
    wc.lpszClassName = "do";
    wc.hCursor = LoadCursorA(0, (char *)IDC_ARROW);
    wc.hbrBackground = GetStockObject(LTGRAY_BRUSH);
    RegisterClassA(&wc);
    HWND M = CreateWindowA("do", "m", WS_OVERLAPPEDWINDOW, 0, 0, 800, 600, 0, 0, 0, 0);
    ShowWindow(M, SW_MAXIMIZE);
    SetForegroundWindow(M);
    pump(1200);
    for (capture = 0; capture < 2; capture++)
    {
        A = CreateWindowExA(WS_EX_TOOLWINDOW, "do", "", WS_POPUP, 200, 200, 200, 100, M, 0, 0, 0);
        B = CreateWindowExA(WS_EX_TOOLWINDOW, "do", "", WS_POPUP, 500, 300, 150, 150, M, 0, 0, 0);
        ShowWindow(A, SW_SHOWNA);
        ShowWindow(B, SW_SHOWNA);
        pump(400);
        printf("%s SetCapture\n", capture ? "with" : "without");
        act(driven, "move", 250, 250);
        act(driven, "down", 250, 250);
        for (i = 0; i < 6; i++)
        {
            POINT p, m = {lx, ly};
            act(driven, "move", points[i].x, points[i].y);
            GetCursorPos(&p);
            m.x = lx, m.y = ly;
            if (last) ClientToScreen(last, &m);
            printf("%-11s asked %d,%d GetCursorPos %ld,%ld message to %s at %ld,%ld%s\n", points[i].name, points[i].x, points[i].y, p.x, p.y,
                   last == A ? "A" : last == B ? "B" : last == M ? "main" : "none", last ? m.x : -1, last ? m.y : -1,
                   p.x == points[i].x && p.y == points[i].y ? "" : "  WRONG");
        }
        act(driven, "up", 0, 0);
        printf("\n");
        DestroyWindow(A);
        DestroyWindow(B);
        pump(200);
    }
    printf("DONE\n");
    return 0;
}
