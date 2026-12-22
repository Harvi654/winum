/* Original MEASURE probe, AI-assisted (Codex). LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define N 32
#define CAP 1024

static int compare(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static ULONGLONG ticks(FILETIME t)
{
    return ((ULONGLONG)t.dwHighDateTime << 32) | t.dwLowDateTime;
}

static ULONGLONG cpu_time(void)
{
    FILETIME start, end, kernel, user;
    if (!GetThreadTimes(GetCurrentThread(), &start, &end, &kernel, &user)) return 0;
    return ticks(kernel) + ticks(user);
}

static int measure(HWND parent, HFONT font, LONGLONG freq, const char *name,
                   const WCHAR *text, int width, DWORD style, int reset)
{
    static const WCHAR coord[] = L"12.3456";
    HWND edit;
    RECT rect;
    WCHAR line[CAP], copy[CAP];
    LARGE_INTEGER a, b, c;
    ULONGLONG before = 0, after;
    int i, j, count = 0, first = 0, total = 0, slow = 0, set[N], read_us[N];
    edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_MULTILINE | style,
                           0, 0, 1000, 1000, parent, NULL, GetModuleHandleW(NULL), NULL);
    if (!edit) return 0;
    SendMessageW(edit, WM_SETFONT, (WPARAM)font, FALSE);
    SendMessageW(edit, EM_GETRECT, 0, (LPARAM)&rect);
    if (width)
    {
        rect.right = rect.left + width;
        SendMessageW(edit, EM_SETRECTNP, 0, (LPARAM)&rect);
        SendMessageW(edit, EM_GETRECT, 0, (LPARAM)&rect);
    }
    for (i = -2; i < N; ++i)
    {
        if (!i) before = cpu_time();
        if (reset && !SendMessageW(edit, WM_SETTEXT, 0, (LPARAM)coord)) goto fail;
        QueryPerformanceCounter(&a);
        if (!SendMessageW(edit, WM_SETTEXT, 0, (LPARAM)text)) goto fail;
        QueryPerformanceCounter(&b);
        count = (int)SendMessageW(edit, EM_GETLINECOUNT, 0, 0);
        if (count < 1 || count > CAP) goto fail;
        total = 0;
        for (j = 0; j < count; ++j)
        {
            int n;
            line[0] = CAP;
            n = (int)SendMessageW(edit, EM_GETLINE, j, (LPARAM)line);
            if (n < 0 || n > CAP) goto fail;
            if (!j) first = n;
            total += n;
        }
        QueryPerformanceCounter(&c);
        if (!GetWindowTextW(edit, copy, CAP) || wcscmp(copy, text)) goto fail;
        if (i < 0) continue;
        set[i] = (int)((b.QuadPart-a.QuadPart)*1000000/freq);
        read_us[i] = (int)((c.QuadPart-b.QuadPart)*1000000/freq);
        if (set[i] >= 16000) ++slow;
    }
    after = cpu_time();
    qsort(set, N, sizeof(int), compare);
    qsort(read_us, N, sizeof(int), compare);
    printf("phase=%s format=%ld lines=%d first=%d units=%d set_us_p50/p95/max=%d/%d/%d "
           "read_us_p95=%d ge16ms=%d loop_cpu_ms=%ld\n", name, rect.right-rect.left,
           count, first, total, set[15], set[30], set[31], read_us[30], slow,
           before && after >= before ? (long)((after-before)/10000) : -1L);
    fflush(stdout);
    DestroyWindow(edit);
    return 1;
fail:
    DestroyWindow(edit);
    return 0;
}

int main(void)
{
    static const WCHAR words[] = L"Set point or choose [Offset/Direction/Angle/Distance] ";
    WCHAR prose[CAP], hard[CAP], soft[CAP], token[CAP], tabs[CAP], short_prompt[123];
    LARGE_INTEGER freq;
    HWND parent;
    HFONT font;
    HDC dc;
    HGDIOBJ old;
    SIZE extent;
    int i, j = 0, width, samples = 0;
    if (!QueryPerformanceFrequency(&freq)) return 1;
    parent = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 1000, 1000, NULL, NULL, GetModuleHandleW(NULL), NULL);
    font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       0, 0, DEFAULT_QUALITY, 0, L"Arial");
    if (!parent || !font || !(dc = GetDC(parent))) return 1;
    for (i = 0; i < 622; ++i)
    {
        prose[i] = words[i % (ARRAYSIZE(words)-1)];
        token[i] = L'0' + i % 10;
        if (i >= 557) continue;
        soft[i] = (i % 81 == 80) ? L' ' : token[i];
        tabs[i] = (i % 12 == 11) ? L'\t' : soft[i];
        hard[j++] = soft[i];
        if (i % 81 == 80) { hard[j++] = L'\r'; hard[j++] = L'\n'; }
    }
    hard[j] = tabs[557] = soft[557] = prose[622] = token[557] = 0;
    memcpy(short_prompt, prose, 122 * sizeof(WCHAR));
    short_prompt[122] = 0;
    old = SelectObject(dc, font);
    if (!GetTextExtentPoint32W(dc, soft, 81, &extent)) return 1;
    width = extent.cx + 1;
    SelectObject(dc, old);
    ReleaseDC(parent, dc);
    printf("case=edit1000 repeats=%d calibrated=%d\n", N, width);
#define RUN(name, text, w, style, reset) do { \
    if (!measure(parent, font, freq.QuadPart, name, text, w, style, reset)) \
    { printf("FAIL phase=%s\n", name); return 1; } \
    ++samples; \
} while (0)
    RUN("coord7", L"12.3456", 0, 0, 0);
    RUN("short122", short_prompt, 0, 0, 0);
    RUN("prose622", prose, 0, 0, 0);
    prose[557] = 0;
    RUN("prose557", prose, 0, 0, 0);
    RUN("after_short", prose, 0, 0, 1);
    RUN("nowrap", prose, 0, ES_AUTOHSCROLL, 0);
    RUN("hard7", hard, 0, 0, 0);
    RUN("soft_full", soft, 0, 0, 0);
    RUN("soft81", soft, width, 0, 0);
    RUN("hard81", hard, width, 0, 0);
    RUN("prose81", prose, width, 0, 0);
    RUN("token81", token, width, 0, 0);
    RUN("tabs", tabs, 0, 0, 0);
    RUN("tabs_nowrap", tabs, 0, ES_AUTOHSCROLL, 0);
    DestroyWindow(parent);
    DeleteObject(font);
    printf("measurement=complete samples=%d\n", samples);
    return 0;
}
