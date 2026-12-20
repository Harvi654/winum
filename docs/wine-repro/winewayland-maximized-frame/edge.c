/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Measure point routing at a restored window's physical right edge. */
#include <windows.h>
#include <stdio.h>

static HWND root, child[3];
static int full, pass, explicit_edge, visits[4];
static const int offsets[] = {1, 2, 4, 5, 8, 9, 16};

static int level(HWND hwnd)
{
    int i;
    if (hwnd == root) return 0;
    for (i = 0; i < 3; i++) if (hwnd == child[i]) return i + 1;
    return -1;
}

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    int n = level(hwnd);
    if (msg == WM_NCCALCSIZE && n == 0 && full) return 0;
    if (msg == WM_NCHITTEST && n >= 0)
    {
        RECT r;
        visits[n]++;
        if (n && pass) return HTTRANSPARENT;
        if (!n && explicit_edge && GetWindowRect(hwnd, &r) &&
            (short)LOWORD(lp) >= r.right - 8 && (short)LOWORD(lp) < r.right)
            return HTRIGHT;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static BOOL sample(const char *phase, int custom, int transparent, int edge)
{
    DWORD start;
    RECT r, c;
    MSG msg;
    HWND parent = root;
    unsigned int i;

    full = custom;
    pass = transparent;
    explicit_edge = edge;
    if (!SetWindowPos(root, HWND_TOP, 80, 80, 640, 420, SWP_FRAMECHANGED | SWP_SHOWWINDOW)) return FALSE;
    for (i = 0; i < 3; i++)
    {
        if (!GetClientRect(parent, &c) || !MoveWindow(child[i], 0, 0, c.right, c.bottom, TRUE)) return FALSE;
        parent = child[i];
    }
    start = GetTickCount();
    while (GetTickCount() - start < 400)
    {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        Sleep(10);
    }

    if (!GetWindowRect(root, &r) || !GetClientRect(root, &c) || IsZoomed(root)) return FALSE;
    SetLastError(0);
    if (!MapWindowPoints(root, NULL, (POINT *)&c, 2) && GetLastError()) return FALSE;
    printf("phase=%s inset=%ld target/root_hit/visits=", phase, r.right - c.right);
    for (i = 0; i < sizeof(offsets)/sizeof(offsets[0]); i++)
    {
        POINT p = {r.right - offsets[i], (r.top + r.bottom) / 2};
        int target, code, mask;
        ZeroMemory(visits, sizeof(visits));
        target = level(WindowFromPoint(p));
        mask = !!visits[0] + 2 * !!visits[1] + 4 * !!visits[2] + 8 * !!visits[3];
        code = (int)SendMessageW(root, WM_NCHITTEST, 0, MAKELPARAM(p.x, p.y));
        printf("%s%d/%d/%x", i ? "," : "", target, code, mask);
    }
    puts("");
    return TRUE;
}

int main(void)
{
    WNDCLASSW cls = {0};
    HWND parent;
    int i;
    SetProcessDPIAware();
    cls.lpfnWndProc = proc;
    cls.hInstance = GetModuleHandleW(NULL);
    cls.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    cls.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    cls.lpszClassName = L"EdgeMeasure";
    if (!RegisterClassW(&cls)) return 1;
    root = CreateWindowW(cls.lpszClassName, L"Edge measurement", WS_OVERLAPPEDWINDOW,
                         80, 80, 640, 420, NULL, NULL, cls.hInstance, NULL);
    if (!root) return 2;
    parent = root;
    for (i = 0; i < 3; i++)
    {
        child[i] = CreateWindowW(cls.lpszClassName, L"", WS_CHILD | WS_VISIBLE,
                                 0, 0, 1, 1, parent, NULL, cls.hInstance, NULL);
        if (!child[i]) return 3;
        parent = child[i];
    }
    printf("case=right offsets=1,2,4,5,8,9,16 frame=%d padded=%d\n",
           GetSystemMetrics(SM_CXFRAME), GetSystemMetrics(SM_CXPADDEDBORDER));
    if (!sample("standard", 0, 0, 0) || !sample("full", 1, 0, 0) ||
        !sample("root-edge", 1, 0, 1) || !sample("pass", 1, 1, 1) ||
        !sample("standard-again", 0, 0, 0)) return 4;
    DestroyWindow(root);
    puts("measurement=complete samples=5");
    return 0;
}
