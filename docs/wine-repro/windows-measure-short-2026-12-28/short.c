/* What does Windows keep when NONCLIENTMETRICS is set in its short size, without iPaddedBorderWidth?
 *
 * Each case starts from numbers that this program sets first, and what comes out is read with
 * SystemParametersInfoForDpi(), which tells the real numbers to programs of every subsystem version. metrics.c
 * did neither: its 5.2 build put back what an old program is told, and the next builds started from that.
 *
 * It only prints. Everything is set for the session only (fWinIni 0) and set back.
 *
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define SHORT_W offsetof(NONCLIENTMETRICSW, iPaddedBorderWidth)
#define SHORT_A offsetof(NONCLIENTMETRICSA, iPaddedBorderWidth)
#define SCROLL 21 /* another number than usual, to see where a scroll width comes from */

static BOOL (WINAPI *pSystemParametersInfoForDpi)(UINT, UINT, void *, UINT, UINT);
static UINT dpi;
static int errors;

static NONCLIENTMETRICSW real(void)
{
    NONCLIENTMETRICSW ncm = {sizeof(ncm)};
    if (!pSystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi))
    {
        printf("    GET for DPI failed, error %lu\n", GetLastError());
        errors++;
    }
    return ncm;
}

static BOOL put(const NONCLIENTMETRICSW *start, int border, int padding, int scroll)
{
    NONCLIENTMETRICSW ncm = *start, now;
    ncm.iBorderWidth = border;
    ncm.iPaddedBorderWidth = padding;
    ncm.iScrollWidth = scroll;
    if (!SystemParametersInfoW(SPI_SETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0)) printf("    SET failed, error %lu\n", GetLastError());
    now = real();
    if (now.iBorderWidth == border && now.iPaddedBorderWidth == padding && now.iScrollWidth == scroll) return TRUE;
    printf(" [start is %d/%d]", now.iBorderWidth, now.iPaddedBorderWidth);
    errors++;
    return FALSE;
}

static void print_real(void)
{
    NONCLIENTMETRICSW ncm = real();
    printf(" %d/%d", ncm.iBorderWidth, ncm.iPaddedBorderWidth);
}

/* read in the short or full size, change the border unless it is -1, and set it */
static void set(BOOL ansi, BOOL full, int border)
{
    BOOL ret;

    if (ansi)
    {
        NONCLIENTMETRICSA ncm;
        memset(&ncm, 0x5a, sizeof(ncm));
        ncm.cbSize = full ? sizeof(ncm) : SHORT_A;
        ret = SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0);
        if (border != -1) ncm.iBorderWidth = border;
        ret = ret && SystemParametersInfoA(SPI_SETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0);
    }
    else
    {
        NONCLIENTMETRICSW ncm;
        memset(&ncm, 0x5a, sizeof(ncm));
        ncm.cbSize = full ? sizeof(ncm) : SHORT_W;
        ret = SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0);
        if (border != -1) ncm.iBorderWidth = border;
        ret = ret && SystemParametersInfoW(SPI_SETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0);
    }
    if (ret) print_real();
    else printf(" failed(%lu)", GetLastError());
}

static void frame(const char *name, DWORD style, DWORD ex_style)
{
    HWND hwnd = CreateWindowExA(ex_style, "short", "short", style, 100, 100, 400, 300, 0, 0, 0, 0);
    RECT r = {0}, client;
    POINT pt = {0};

    if (!hwnd)
    {
        printf("    %-26s no window, error %lu\n", name, GetLastError());
        errors++;
        return;
    }
    AdjustWindowRectEx(&r, style, FALSE, ex_style);
    printf("    %-26s AdjustWindowRectEx %ld,%ld,%ld,%ld", name, r.left, r.top, r.right, r.bottom);
    GetWindowRect(hwnd, &r);
    GetClientRect(hwnd, &client);
    ClientToScreen(hwnd, &pt);
    printf("   window %ld,%ld,%ld,%ld\n", r.left - pt.x, r.top - pt.y, r.right - pt.x - client.right, r.bottom - pt.y - client.bottom);
    DestroyWindow(hwnd);
}

static void sizes(void)
{
    NONCLIENTMETRICSW ncm = real();
    HFONT font = CreateFontIndirectW(&ncm.lfCaptionFont), old;
    HDC hdc = GetDC(0);
    TEXTMETRICW tm;
    SIZE size;

    old = SelectObject(hdc, font);
    GetTextMetricsW(hdc, &tm);
    GetTextExtentPointA(hdc, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz", 52, &size);
    DeleteObject(SelectObject(hdc, old));
    ReleaseDC(0, hdc);
    printf("    real %d/%d scroll %d captionwidth %d captionheight %d | CXSIZE %d CYSIZE %d CXFRAME %d CXPADDEDBORDER %d CXMIN %d CYMIN %d"
           " | caption font: height %ld average %ld, 52 letters %ld\n",
           ncm.iBorderWidth, ncm.iPaddedBorderWidth, ncm.iScrollWidth, ncm.iCaptionWidth, ncm.iCaptionHeight, GetSystemMetrics(SM_CXSIZE),
           GetSystemMetrics(SM_CYSIZE), GetSystemMetrics(SM_CXFRAME), GetSystemMetrics(SM_CXPADDEDBORDER), GetSystemMetrics(SM_CXMIN),
           GetSystemMetrics(SM_CYMIN), tm.tmHeight, tm.tmAveCharWidth, size.cx);
}

int main(void)
{
    static const int starts[][2] = {{1, 4}, {5, 0}, {5, 7}, {3, 4}, {1, 0}, {2, 1}};
    static const int borders[] = {-1, 0, 1, 2, 3, 4, 5, 6, 8, 9, 11, 12, 13, 20};
    WNDCLASSA wc = {0, DefWindowProcA, 0, 0, GetModuleHandleA(NULL), 0, 0, 0, 0, "short"};
    NONCLIENTMETRICSW saved, now;
    int i, j, ansi, full, border;
    HDC hdc;

    pSystemParametersInfoForDpi = (void *)GetProcAddress(GetModuleHandleA("user32.dll"), "SystemParametersInfoForDpi");
    if (!pSystemParametersInfoForDpi)
    {
        printf("INVALID, SystemParametersInfoForDpi is missing\n");
        return 2;
    }
    RegisterClassA(&wc);
    hdc = GetDC(0);
    dpi = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(0, hdc);

    printf("1. As it is, DPI %u. Numbers are border/padding as they really are\n", dpi);
    saved = real();
    sizes();
    frame("overlapped window", WS_OVERLAPPEDWINDOW, 0);
    frame("caption, no sizing frame", WS_CAPTION | WS_SYSMENU, 0);
    frame("dialog, modal frame", WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME, WS_EX_DLGMODALFRAME);
    frame("tool window", WS_POPUP | WS_CAPTION | WS_SYSMENU, WS_EX_TOOLWINDOW);
    if (put(&saved, saved.iBorderWidth, saved.iPaddedBorderWidth, saved.iScrollWidth))
    {
        printf("   the same numbers, but set\n");
        sizes();
    }

    printf("2. SET. In each line: the start, then what a border of N gives. \"same\" sets what was read\n    %-24s", "");
    for (j = 0; j < ARRAYSIZE(borders); j++) if (borders[j] == -1) printf(" same"); else printf(" %d", borders[j]);
    printf("\n");
    for (ansi = 0; ansi < 2; ansi++) for (full = 0; full < 2; full++) for (i = 0; i < ARRAYSIZE(starts); i++)
    {
        printf("    %-7s %-5s %2d/%d :", ansi ? "ANSI" : "Unicode", full ? "full" : "short", starts[i][0], starts[i][1]);
        for (j = 0; j < ARRAYSIZE(borders); j++) if (put(&saved, starts[i][0], starts[i][1], saved.iScrollWidth)) set(ansi, full, borders[j]);
        printf("\n");
        fflush(stdout);
    }

    printf("3. SPI_SETBORDER, from a session scroll width of %d. border/padding, scroll width, SPI_GETBORDER\n", SCROLL);
    for (i = 0; i < ARRAYSIZE(starts); i++)
    {
        printf("    %2d/%d :", starts[i][0], starts[i][1]);
        for (j = 1; j < ARRAYSIZE(borders); j++)
        {
            if (!put(&saved, starts[i][0], starts[i][1], SCROLL)) continue;
            if (!SystemParametersInfoW(SPI_SETBORDER, borders[j], NULL, 0)) printf(" failed(%lu)", GetLastError());
            now = real();
            border = -1;
            SystemParametersInfoW(SPI_GETBORDER, 0, &border, 0);
            printf("  %d: %d/%d %d %d", borders[j], now.iBorderWidth, now.iPaddedBorderWidth, now.iScrollWidth, border);
        }
        printf("\n");
        fflush(stdout);
    }

    printf("4. At the end\n");
    if (!put(&saved, saved.iBorderWidth, saved.iPaddedBorderWidth, saved.iScrollWidth)) printf("NOT SET BACK, restore the snapshot\n");
    else printf("%s\n", errors ? "set back, but INVALID: see the lines above" : "everything is set back");
    sizes();
    return errors != 0;
}
