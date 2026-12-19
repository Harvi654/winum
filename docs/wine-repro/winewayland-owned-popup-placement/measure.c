/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Record observations only. Never read a foreign window's text. */
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>

static void pump(DWORD ms)
{
    DWORD start = GetTickCount();
    MSG msg;
    do
    {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(5);
    } while (GetTickCount() - start < ms);
}

static HWND root, strip, edit, nested;
static const char *which(HWND hwnd)
{
    if (!hwnd) return "none";
    if (hwnd == root) return "root";
    if (hwnd == strip) return "strip";
    if (hwnd == edit) return "edit";
    if (hwnd == nested) return "nested";
    return "other";
}

static int sample(const char *phase, HWND hwnd, int x, int y)
{
    RECT r;
    POINT pt;
    COLORREF pixel = CLR_INVALID;
    HDC dc;
    pump(350);
    if (!GetWindowRect(hwnd, &r)) return 0;
    pt.x = x + 12;
    pt.y = y + 12;
    if ((dc = GetDC(NULL)))
    {
        pixel = GetPixel(dc, pt.x, pt.y);
        ReleaseDC(NULL, dc);
    }
    printf("phase=%s want=%d,%d rect=%ld,%ld,%ld,%ld owner=%s active=%s focus=%s "
           "hit_self=%d pixel_bgr=%08lx edit_len=%d\n", phase, x, y,
           r.left, r.top, r.right, r.bottom, which(GetWindow(hwnd, GW_OWNER)),
           GetActiveWindow() == hwnd ? "self" : which(GetActiveWindow()), which(GetFocus()),
           GetAncestor(WindowFromPoint(pt), GA_ROOT) == hwnd, pixel, edit ? GetWindowTextLengthW(edit) : -1);
    return 1;
}

static int synthetic(void)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc = {0};
    RECT r;
    int x, y;
    HWND panel;
    DWORD popup = WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    UINT quiet = SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOSENDCHANGING | SWP_DEFERERASE;
    wc.hInstance = inst;
    wc.lpfnWndProc = DefWindowProcW;
    wc.lpszClassName = L"PlacementProbe";
    wc.hbrBackground = CreateSolidBrush(RGB(32, 180, 90));
    if (!wc.hbrBackground || !RegisterClassW(&wc)) return 1;
    root = CreateWindowW(L"STATIC", L"Owner", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN,
                         48, 48, 640, 464, NULL, NULL, inst, NULL);
    if (!root || !GetWindowRect(root, &r)) return 1;
    x = r.left + 72;
    y = r.bottom - 72;
    strip = CreateWindowW(wc.lpszClassName, L"Strip", popup, x, y, 480, 36, root, NULL, inst, NULL);
    if (!strip) return 1;
    edit = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                         40, 4, 420, 26, strip, NULL, inst, NULL);
    nested = CreateWindowExW(WS_EX_NOACTIVATE, wc.lpszClassName, L"Nested", WS_POPUP,
                             x + 40, y - 36, 112, 36, strip, NULL, inst, NULL);
    if (!edit || !nested) return 1;
    ShowWindow(strip, SW_SHOWNOACTIVATE);
    ShowWindow(nested, SW_SHOWNOACTIVATE);
    if (!sample("idle", strip, x, y)) return 1;
    SetActiveWindow(strip);
    SetFocus(edit);
    if (!SetWindowPos(root, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE)) return 1;
    if (!SetWindowPos(strip, HWND_TOP, 0, 0, 0, 0, quiet)) return 1;
    if (GetFocus() == edit) SendMessageW(edit, WM_CHAR, 'X', 1);
    if (!sample("active-restack", strip, x, y) || !sample("nested", nested, x + 40, y - 36)) return 1;
    if (!SetWindowPos(strip, NULL, x, y, 480, 36, SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOREDRAW)) return 1;
    SetActiveWindow(root);
    if (!sample("return", strip, x, y)) return 1;
    DestroyWindow(strip);
    strip = edit = nested = NULL;
    x = r.left + 14;
    y = r.top + 44;
    for (int i = 0; i < 3; i++)
    {
        DWORD style = i == 1 ? WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_DLGFRAME : popup;
        panel = CreateWindowExW(i == 1 ? WS_EX_DLGMODALFRAME : 0, wc.lpszClassName,
                                L"Upper left", style, x, y, 256, 200, i == 2 ? NULL : root, NULL, inst, NULL);
        if (!panel) return 1;
        if (i == 1) EnableWindow(root, FALSE);
        ShowWindow(panel, SW_SHOW);
        if (!sample(i == 0 ? "owned-menu" : i == 1 ? "captioned" : "unowned", panel, x, y)) return 1;
        if (i == 1) EnableWindow(root, TRUE);
        DestroyWindow(panel);
        SetActiveWindow(root);
    }
    /* CreateWindow can add a caption to overlapped windows. Set the
     * observed borderless style explicitly before the first show. */
    panel = CreateWindowExW(0, wc.lpszClassName, L"Application menu", popup,
                            x, y, 256, 200, root, NULL, inst, NULL);
    if (!panel) return 1;
    SetLastError(0);
    if (!SetWindowLongW(panel, GWL_STYLE, WS_SYSMENU | WS_CLIPSIBLINGS | WS_CLIPCHILDREN) &&
        GetLastError()) return 1;
    if (!SetWindowPos(panel, HWND_TOP, x, y, 256, 200, SWP_FRAMECHANGED | SWP_SHOWWINDOW)) return 1;
    if (!sample("application-menu", panel, x, y)) return 1;
    printf("application_style=%08lx/%08lx\n", (DWORD)GetWindowLongW(panel, GWL_STYLE),
           (DWORD)GetWindowLongW(panel, GWL_EXSTYLE));
    DestroyWindow(panel);
    DestroyWindow(root);
    UnregisterClassW(wc.lpszClassName, inst);
    DeleteObject(wc.hbrBackground);
    puts("measurement=complete samples=8");
    return 0;
}

/* Opt-in only. Observe one running acad.exe on this desktop. */
struct record
{
    HWND hwnd, owner;
    RECT rect;
    DWORD style, ex;
    BOOL seen, visible, enabled, active;
};
static struct record windows[256];
static unsigned count, events;
static DWORD pid, start;
static int overflow;

static unsigned id(HWND hwnd)
{
    unsigned i;
    if (!hwnd) return 0;
    for (i = 1; i <= count; i++) if (windows[i].hwnd == hwnd) return i;
    if (count == 255) { overflow = 1; return 0; }
    windows[++count].hwnd = hwnd;
    return count;
}

static BOOL CALLBACK observe(HWND hwnd, LPARAM unused)
{
    DWORD process = 0;
    struct record *w;
    RECT r;
    HWND owner;
    DWORD style, ex;
    BOOL enabled, active;
    unsigned n;
    GetWindowThreadProcessId(hwnd, &process);
    if (process != pid || !IsWindowVisible(hwnd) || !GetWindowRect(hwnd, &r) ||
        r.right - r.left < 40 || r.bottom - r.top < 16) return TRUE;
    if (!(n = id(hwnd))) return FALSE;
    w = &windows[n];
    w->seen = TRUE;
    style = GetWindowLongW(hwnd, GWL_STYLE);
    ex = GetWindowLongW(hwnd, GWL_EXSTYLE);
    owner = GetWindow(hwnd, GW_OWNER);
    enabled = IsWindowEnabled(hwnd);
    active = GetForegroundWindow() == hwnd;
    if (!w->visible || w->owner != owner || w->enabled != enabled || w->active != active ||
        w->style != style || w->ex != ex || !EqualRect(&w->rect, &r))
    {
        printf("t=%lu W%u %s owner=W%u fg=%d enabled=%d style=%08lx/%08lx rect=%ld,%ld,%ld,%ld\n",
               GetTickCount() - start, n, w->visible ? "change" : "show", id(owner),
               active, enabled, style, ex, r.left, r.top, r.right, r.bottom);
        events++;
    }
    w->visible = TRUE;
    w->rect = r;
    w->style = style;
    w->ex = ex;
    w->owner = owner;
    w->active = active;
    w->enabled = enabled;
    return TRUE;
}

static int watch(void)
{
    PROCESSENTRY32W pe = {0};
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    unsigned i, found = 0;
    if (snap == INVALID_HANDLE_VALUE) return 2;
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) do
    {
        if (!lstrcmpiW(pe.szExeFile, L"acad.exe"))
        {
            pid = pe.th32ProcessID;
            found++;
        }
    } while (Process32NextW(snap, &pe));
    CloseHandle(snap);
    if (found != 1) { printf("acad_count=%u need=1\n", found); return 2; }
    puts("watch_seconds=45");
    start = GetTickCount();
    do
    {
        for (i = 1; i <= count; i++) windows[i].seen = FALSE;
        if (!EnumWindows(observe, 0) || overflow) return 3;
        for (i = 1; i <= count; i++)
            if (!windows[i].seen && windows[i].visible)
            {
                printf("t=%lu W%u absent\n", GetTickCount() - start, i);
                windows[i].visible = FALSE;
            }
        Sleep(100);
    } while (GetTickCount() - start < 45000 && events < 250);
    printf("watch_events=%u capped=%d\n", events, events >= 250);
    return !events || events >= 250;
}

int main(int argc, char **argv)
{
    SetProcessDPIAware();
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc == 2 && !strcmp(argv[1], "watch")) return watch();
    if (argc != 1) return 2;
    return synthetic();
}
