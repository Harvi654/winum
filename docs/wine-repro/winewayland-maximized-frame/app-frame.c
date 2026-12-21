/* AI-assisted (Codex), original code. LGPL-2.1-or-later.
 * Observe public window geometry and hit tests. No input injection. */
#include <windows.h>
#include <dwmapi.h>
#include <tlhelp32.h>
#include <stdio.h>

static DWORD pid;

static BOOL belongs(HWND hwnd)
{
    DWORD owner = 0;
    return hwnd && GetWindowThreadProcessId(hwnd, &owner) && owner == pid;
}

static int hit(HWND hwnd, POINT p)
{
    DWORD_PTR result;
    if (!belongs(hwnd) || !SendMessageTimeoutW(hwnd, WM_NCHITTEST, 0,
        MAKELPARAM(p.x, p.y), SMTO_ABORTIFHUNG | SMTO_BLOCK, 100, &result)) return -99;
    return (int)result;
}

static void insets(const char *label, RECT w, RECT c)
{
    printf(" %s=%ld,%ld,%ld,%ld", label, c.left-w.left, c.top-w.top,
           w.right-c.right, w.bottom-c.bottom);
}

static BOOL sample(HWND root, RECT w)
{
    static const int offsets[] = {1,2,4,5,8,9,16};
    MONITORINFO mi = {0};
    RECT c, frame, end;
    BOOL zoom = IsZoomed(root);
    unsigned side, i;
    mi.cbSize = sizeof(mi);
    if (!GetClientRect(root, &c) || !ClientToScreen(root, (POINT *)&c.left) ||
        !ClientToScreen(root, (POINT *)&c.right) ||
        !GetMonitorInfoW(MonitorFromWindow(root, MONITOR_DEFAULTTONEAREST), &mi)) return FALSE;
    printf("zoom=%d outer=%ldx%ld frame=%d", zoom, w.right-w.left, w.bottom-w.top,
           GetSystemMetrics(SM_CXFRAME));
    insets("client",w,c);
    insets("work",w,mi.rcWork);
    if (DwmGetWindowAttribute(root, DWMWA_EXTENDED_FRAME_BOUNDS, &frame, sizeof(frame)) == S_OK)
        insets("dwm",w,frame);
    else printf(" dwm=?");
    putchar('\n');
    if (!zoom) for (side=0; side<4; side++)
    {
        printf("side=%c target/hit/root=", "LRTB"[side]);
        for (i=0; i<sizeof(offsets)/sizeof(offsets[0]); i++)
        {
            int d = offsets[i], code;
            POINT p = {(w.left+w.right)/2, (w.top+w.bottom)/2};
            HWND target;
            char role;
            if (side == 0) p.x = w.left+d-1;
            if (side == 1) p.x = w.right-d;
            if (side == 2) p.y = w.top+d-1;
            if (side == 3) p.y = w.bottom-d;
            target = WindowFromPoint(p);
            role = !belongs(target) ? '?' : target == root ? 'R' : IsChild(root,target) ? 'C' : 'O';
            code = hit(root,p);
            printf("%s%c/%d/%d", i ? "," : "", role, target == root ? code : hit(target,p), code);
        }
        putchar('\n');
    }
    return GetForegroundWindow() == root && IsZoomed(root) == zoom &&
           GetWindowRect(root,&end) && EqualRect(&w,&end);
}

int main(void)
{
    HANDLE snap;
    PROCESSENTRY32W pe = {0};
    unsigned found = 0, seen = 0, stable = 0;
    HWND last = NULL;
    RECT prev = {0};
    DWORD start;
    SetProcessDPIAware();
    snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if (snap == INVALID_HANDLE_VALUE) return 2;
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap,&pe)) do
    {
        if (!lstrcmpiW(pe.szExeFile,L"acad.exe")) { pid = pe.th32ProcessID; found++; }
    } while (Process32NextW(snap,&pe));
    CloseHandle(snap);
    if (found != 1) { printf("acad_count=%u need=1\n",found); return 2; }
    puts("offsets=1,2,4,5,8,9,16");
    start = GetTickCount();
    while (GetTickCount()-start < 30000 && seen != 3)
    {
        HWND root;
        RECT w;
        unsigned bit;
        Sleep(100);
        root = GetForegroundWindow();
        if (!belongs(root) || GetWindow(root,GW_OWNER) || IsIconic(root) ||
            !(GetWindowLongW(root,GWL_STYLE) & WS_THICKFRAME) || !GetWindowRect(root,&w) ||
            w.right-w.left < 400 || w.bottom-w.top < 250) { stable = 0; continue; }
        if (last != root || !EqualRect(&prev,&w)) { last=root; prev=w; stable=0; }
        bit = IsZoomed(root) ? 2 : 1;
        if (++stable < 10 || (seen & bit)) continue;
        if (!sample(root,w)) { puts("unstable=1"); stable=0; continue; }
        seen |= bit;
        puts("stable=1");
        fflush(stdout);
    }
    printf("restored=%u maximized=%u\n",seen & 1,seen >> 1);
    return seen == 3 ? 0 : 3;
}
