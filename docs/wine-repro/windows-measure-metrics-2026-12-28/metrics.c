/* NONCLIENTMETRICS with and without iPaddedBorderWidth, read and set, and the sizes that depend on it.
 *
 * Built twice, for subsystem 5.2 and 6.0, because Windows tells them different numbers. "metrics.exe" runs all.
 * "metrics.exe show TEXT" prints the numbers in one line, the other build is asked so.
 *
 * It only prints. Everything that is set is set for the session only (fWinIni 0) and set back.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define SHORT_W offsetof(NONCLIENTMETRICSW, iPaddedBorderWidth)
#define SHORT_A offsetof(NONCLIENTMETRICSA, iPaddedBorderWidth)
#define UNTOUCHED 0x5a5a5a5a

static BOOL (WINAPI *pSystemParametersInfoForDpi)(UINT, UINT, void *, UINT, UINT);
static int (WINAPI *pGetSystemMetricsForDpi)(int, UINT);
static BOOL (WINAPI *pAdjustWindowRectExForDpi)(RECT *, DWORD, BOOL, DWORD, UINT);
static char other[MAX_PATH];

static const struct { int index; const char *name; } sizes[] =
{
#define X(n) {n, #n}
    X(SM_CXFRAME), X(SM_CYFRAME), X(SM_CXPADDEDBORDER), X(SM_CXDLGFRAME), X(SM_CYDLGFRAME), X(SM_CXBORDER), X(SM_CXEDGE),
    X(SM_CXSIZE), X(SM_CYSIZE), X(SM_CXSMSIZE), X(SM_CYSMSIZE), X(SM_CYCAPTION), X(SM_CYSMCAPTION), X(SM_CXMIN), X(SM_CYMIN),
    X(SM_CXMINTRACK), X(SM_CYMINTRACK), X(SM_CXMAXTRACK), X(SM_CYMAXTRACK), X(SM_CXMAXIMIZED), X(SM_CYMAXIMIZED),
    X(SM_CXFULLSCREEN), X(SM_CYFULLSCREEN), X(SM_CYMENU), X(SM_CXVSCROLL), X(SM_CXSCREEN), X(SM_CYSCREEN),
#undef X
};

static const struct { DWORD style, ex_style; const char *name; } styles[] =
{
    {WS_OVERLAPPEDWINDOW, 0, "overlapped window"},
    {WS_CAPTION | WS_SYSMENU, 0, "caption, no sizing frame"},
    {WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME, 0, "dialog, modal frame"},
    {WS_POPUP | WS_CAPTION | WS_SYSMENU, WS_EX_DLGMODALFRAME, "dialog, WS_EX_DLGMODALFRAME"},
    {WS_POPUP | WS_CAPTION | WS_SYSMENU, WS_EX_TOOLWINDOW, "tool window"},
    {WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME, WS_EX_TOOLWINDOW, "tool window with a sizing frame"},
    {WS_POPUP | WS_THICKFRAME, 0, "sizing frame, no caption"},
    {WS_POPUP | WS_DLGFRAME, 0, "WS_DLGFRAME"},
    {WS_POPUP | WS_BORDER, 0, "WS_BORDER"},
};

static NONCLIENTMETRICSW get_all(void)
{
    NONCLIENTMETRICSW ncm = {sizeof(ncm)};
    ncm.iPaddedBorderWidth = UNTOUCHED;
    if (!SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0)) printf("  GET failed, error %lu\n", GetLastError());
    return ncm;
}

static void show(const char *text)
{
    NONCLIENTMETRICSW ncm = get_all();
    printf("    %-34s border %d padding %d scroll %d caption %d | CXFRAME %d CXPADDEDBORDER %d CXDLGFRAME %d CXMIN %d CYMIN %d\n", text,
           ncm.iBorderWidth, ncm.iPaddedBorderWidth, ncm.iScrollWidth, ncm.iCaptionHeight, GetSystemMetrics(SM_CXFRAME),
           GetSystemMetrics(SM_CXPADDEDBORDER), GetSystemMetrics(SM_CXDLGFRAME), GetSystemMetrics(SM_CXMIN), GetSystemMetrics(SM_CYMIN));
    fflush(stdout);
}

static void show_both(const char *text)
{
    char command[2 * MAX_PATH + 100];
    STARTUPINFOA si = {sizeof(si)};
    PROCESS_INFORMATION pi;

    show(text);
    sprintf(command, "\"%s\" show \"  seen by the other build\"", other);
    if (!CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi))
    {
        printf("    the other build can't be started, error %lu\n", GetLastError());
        return;
    }
    WaitForSingleObject(pi.hProcess, 10000);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

/* the four ways: Unicode or ANSI, with or without the padding */
static BOOL call(UINT action, BOOL ansi, BOOL full, UINT ui_param, int *border, int *scroll, int *padding)
{
    BOOL ret;

    if (ansi)
    {
        NONCLIENTMETRICSA ncm;
        memset(&ncm, 0x5a, sizeof(ncm));
        ncm.cbSize = full ? sizeof(ncm) : SHORT_A;
        if (action == SPI_SETNONCLIENTMETRICS)
        {
            SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0);
            ncm.iBorderWidth = *border;
            ncm.iScrollWidth = *scroll;
            ncm.iPaddedBorderWidth = *padding;
        }
        SetLastError(0xdeadbeef);
        ret = SystemParametersInfoA(action, ui_param == ~0u ? ncm.cbSize : ui_param, &ncm, 0);
        *border = ncm.iBorderWidth; *scroll = ncm.iScrollWidth; *padding = ncm.iPaddedBorderWidth;
    }
    else
    {
        NONCLIENTMETRICSW ncm;
        memset(&ncm, 0x5a, sizeof(ncm));
        ncm.cbSize = full ? sizeof(ncm) : SHORT_W;
        if (action == SPI_SETNONCLIENTMETRICS)
        {
            SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0);
            ncm.iBorderWidth = *border;
            ncm.iScrollWidth = *scroll;
            ncm.iPaddedBorderWidth = *padding;
        }
        SetLastError(0xdeadbeef);
        ret = SystemParametersInfoW(action, ui_param == ~0u ? ncm.cbSize : ui_param, &ncm, 0);
        *border = ncm.iBorderWidth; *scroll = ncm.iScrollWidth; *padding = ncm.iPaddedBorderWidth;
    }
    return ret;
}

static void restore(NONCLIENTMETRICSW *saved)
{
    NONCLIENTMETRICSW now;

    if (!SystemParametersInfoW(SPI_SETNONCLIENTMETRICS, sizeof(*saved), saved, 0)) printf("  RESTORE failed, error %lu\n", GetLastError());
    now = get_all();
    if (now.iBorderWidth != saved->iBorderWidth || now.iPaddedBorderWidth != saved->iPaddedBorderWidth || now.iScrollWidth != saved->iScrollWidth)
        printf("  RESTORE gives other numbers: border %d padding %d scroll %d\n", now.iBorderWidth, now.iPaddedBorderWidth, now.iScrollWidth);
}

static const char *text(BOOL ansi, BOOL full)
{
    return ansi ? full ? "ANSI full" : "ANSI short" : full ? "Unicode full" : "Unicode short";
}

static void print_sizes(void)
{
    int i;

    for (i = 0; i < ARRAYSIZE(sizes); i++)
    {
        printf("    %-18s %5d", sizes[i].name, GetSystemMetrics(sizes[i].index));
        if (pGetSystemMetricsForDpi)
            printf("   at 96 %5d  120 %5d  144 %5d  192 %5d", pGetSystemMetricsForDpi(sizes[i].index, 96), pGetSystemMetricsForDpi(sizes[i].index, 120),
                   pGetSystemMetricsForDpi(sizes[i].index, 144), pGetSystemMetricsForDpi(sizes[i].index, 192));
        printf("\n");
    }
}

static void print_frames(BOOL windows)
{
    static const UINT dpis[] = {96, 120, 144, 192};
    int i, j;

    for (i = 0; i < ARRAYSIZE(styles); i++)
    {
        RECT r = {0}, client;
        POINT pt = {0};
        HWND hwnd;

        AdjustWindowRectEx(&r, styles[i].style, FALSE, styles[i].ex_style);
        printf("    %-32s %ld,%ld,%ld,%ld", styles[i].name, r.left, r.top, r.right, r.bottom);
        for (j = 0; pAdjustWindowRectExForDpi && j < ARRAYSIZE(dpis); j++)
        {
            SetRectEmpty(&r);
            pAdjustWindowRectExForDpi(&r, styles[i].style, FALSE, styles[i].ex_style, dpis[j]);
            printf("   at %u %ld,%ld,%ld,%ld", dpis[j], r.left, r.top, r.right, r.bottom);
        }
        if (windows)
        {
            hwnd = CreateWindowExA(styles[i].ex_style, "metrics", "metrics", styles[i].style, 100, 100, 400, 300, 0, 0, 0, 0);
            GetWindowRect(hwnd, &r);
            GetClientRect(hwnd, &client);
            ClientToScreen(hwnd, &pt);
            printf("   window %ld,%ld,%ld,%ld", r.left - pt.x, r.top - pt.y, r.right - pt.x - client.right, r.bottom - pt.y - client.bottom);
            DestroyWindow(hwnd);
        }
        printf("\n");
    }
}

int main(int argc, char **argv)
{
    static const UINT dpis[] = {96, 120, 144, 192};
    static const int borders[][2] = {{1, 0}, {1, 4}, {1, 10}, {3, 0}, {3, 4}, {5, 0}};
    HMODULE user32 = GetModuleHandleA("user32.dll");
    WNDCLASSA wc = {0, DefWindowProcA, 0, 0, GetModuleHandleA(NULL), 0, 0, 0, 0, "metrics"};
    int i, ansi, full, border, scroll, padding, bad = 0;
    NONCLIENTMETRICSW saved, now;
    char *p, *name;
    BOOL ret;

    if (argc > 2 && !strcmp(argv[1], "show"))
    {
        show(argv[2]);
        return 0;
    }
    /* metrics5.2-64.exe and metrics6.0-64.exe */
    GetModuleFileNameA(NULL, other, sizeof(other));
    name = strrchr(other, '\\');
    if (name && (p = strstr(name, "5.2"))) memcpy(p, "6.0", 3);
    else if (name && (p = strstr(name, "6.0"))) memcpy(p, "5.2", 3);

    pSystemParametersInfoForDpi = (void *)GetProcAddress(user32, "SystemParametersInfoForDpi");
    pGetSystemMetricsForDpi = (void *)GetProcAddress(user32, "GetSystemMetricsForDpi");
    pAdjustWindowRectExForDpi = (void *)GetProcAddress(user32, "AdjustWindowRectExForDpi");
    RegisterClassA(&wc);

    saved = get_all();
    printf("1. As it is\n");
    show_both("start");

    printf("2. GET. A number that wasn't written is %d\n", UNTOUCHED);
    for (ansi = 0; ansi < 2; ansi++) for (full = 1; full >= 0; full--) for (i = 0; i < 2; i++)
    {
        ret = call(SPI_GETNONCLIENTMETRICS, ansi, full, i ? 0 : ~0u, &border, &scroll, &padding);
        printf("    %-13s uiParam %-6s ret %d error %#lx border %d scroll %d padding %d\n", text(ansi, full), i ? "0" : "cbSize", ret, GetLastError(),
               border, scroll, padding);
    }
    if (pSystemParametersInfoForDpi) for (full = 1; full >= 0; full--) for (i = 0; i < ARRAYSIZE(dpis); i++)
    {
        NONCLIENTMETRICSW ncm;
        memset(&ncm, 0x5a, sizeof(ncm));
        ncm.cbSize = full ? sizeof(ncm) : SHORT_W;
        SetLastError(0xdeadbeef);
        ret = pSystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0, dpis[i]);
        printf("    ForDpi %-13s %3u ret %d error %#lx border %d scroll %d caption %d padding %d\n", text(FALSE, full), dpis[i], ret, GetLastError(),
               ncm.iBorderWidth, ncm.iScrollWidth, ncm.iCaptionHeight, ncm.iPaddedBorderWidth);
    }

    printf("3. SET of another number (scroll + 1). Does the padding stay?\n");
    for (ansi = 0; ansi < 2; ansi++) for (full = 1; full >= 0; full--)
    {
        call(SPI_GETNONCLIENTMETRICS, ansi, full, ~0u, &border, &scroll, &padding);
        scroll++;
        ret = call(SPI_SETNONCLIENTMETRICS, ansi, full, ~0u, &border, &scroll, &padding);
        printf("  %s ret %d error %#lx\n", text(ansi, full), ret, GetLastError());
        show_both("after it");
        restore(&saved);
    }

    printf("4. SET of padding 7 with the full size, then of border 2 in each way\n");
    for (ansi = 0; ansi < 2; ansi++) for (full = 1; full >= 0; full--)
    {
        now = saved;
        now.iPaddedBorderWidth = 7;
        ret = SystemParametersInfoW(SPI_SETNONCLIENTMETRICS, sizeof(now), &now, 0);
        printf("  %s, padding 7 ret %d\n", text(ansi, full), ret);
        show_both("after padding 7");
        call(SPI_GETNONCLIENTMETRICS, ansi, full, ~0u, &border, &scroll, &padding);
        border = 2;
        ret = call(SPI_SETNONCLIENTMETRICS, ansi, full, ~0u, &border, &scroll, &padding);
        printf("   border 2 ret %d error %#lx\n", ret, GetLastError());
        show_both("after border 2");
        restore(&saved);
    }

    printf("5. SPI_SETBORDER\n");
    for (i = 1; i < 7; i += 2)
    {
        ret = SystemParametersInfoW(SPI_SETBORDER, i, NULL, 0);
        printf("  %d: ret %d\n", i, ret);
        border = -1;
        SystemParametersInfoW(SPI_GETBORDER, 0, &border, 0);
        printf("    SPI_GETBORDER %d\n", border);
        show_both("after it");
        restore(&saved);
    }

    printf("6. The sizes, and the frames left,top,right,bottom\n");
    print_sizes();
    print_frames(TRUE);
    for (i = 0; i < ARRAYSIZE(borders); i++)
    {
        now = saved;
        now.iBorderWidth = borders[i][0];
        now.iPaddedBorderWidth = borders[i][1];
        ret = SystemParametersInfoW(SPI_SETNONCLIENTMETRICS, sizeof(now), &now, 0);
        printf("  set border %d padding %d ret %d\n", borders[i][0], borders[i][1], ret);
        show_both("after it");
        print_sizes();
        print_frames(FALSE);
        restore(&saved);
    }

    printf("7. At the end\n");
    show_both("end");
    now = get_all();
    if (now.iBorderWidth != saved.iBorderWidth || now.iPaddedBorderWidth != saved.iPaddedBorderWidth || now.iScrollWidth != saved.iScrollWidth) bad = 1;
    printf("%s\n", bad ? "NOT SET BACK, restore the snapshot" : "everything is set back");
    return bad;
}
