/* Original MEASURE probe, AI-assisted (Codex). LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#define N 32

static const WCHAR prompt[] = L"Choose a segment or specify a point for the next measurement";
static const WCHAR short_text[] = L"12.345";
static const WCHAR token[] = L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz01234567";

static int compare(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int measure(HWND parent, HFONT font, int width, DWORD extra, const char *name,
                   const WCHAR *text, int alternate, LONGLONG freq)
{
    HWND edit;
    RECT rect;
    WCHAR line[256], copy[256];
    LARGE_INTEGER a, b, c;
    int i, times[N], reads[N], lines = 0, first = 0, slow = 0;
    edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_MULTILINE | extra,
                           0, 0, width, 19, parent, NULL, GetModuleHandleW(NULL), NULL);
    if (!edit) return 0;
    SendMessageW(edit, WM_SETFONT, (WPARAM)font, FALSE);
    SendMessageW(edit, EM_GETRECT, 0, (LPARAM)&rect);
    for (i = -2; i < N; ++i)
    {
        const WCHAR *value = alternate && i % 2 == 0 ? short_text : text;
        int n, count, j;
        QueryPerformanceCounter(&a);
        if (!SendMessageW(edit, WM_SETTEXT, 0, (LPARAM)value)) goto fail;
        QueryPerformanceCounter(&b);
        count = (int)SendMessageW(edit, EM_GETLINECOUNT, 0, 0);
        if (count < 1 || count > 256) goto fail;
        for (j = 0; j < count; ++j)
        {
            line[0] = 256;
            n = (int)SendMessageW(edit, EM_GETLINE, j, (LPARAM)line);
            if (n < 0 || n > 256) goto fail;
            if (!j) first = n;
        }
        QueryPerformanceCounter(&c);
        if (!GetWindowTextW(edit, copy, 256) || wcscmp(copy, value)) goto fail;
        if (i < 0) continue;
        times[i] = (int)((b.QuadPart-a.QuadPart)*1000000/freq);
        reads[i] = (int)((c.QuadPart-b.QuadPart)*1000000/freq);
        if (times[i] >= 16000) ++slow;
        lines = count;
    }
    qsort(times, N, sizeof(int), compare);
    qsort(reads, N, sizeof(int), compare);
    printf("phase=%s width=%d format=%ld lines=%d first=%d set_us_p50/p95/max=%d/%d/%d read_us_p95=%d ge16ms=%d\n",
           name, width, rect.right-rect.left, lines, first, times[15], times[30], times[31], reads[30], slow);
    fflush(stdout);
    DestroyWindow(edit);
    return 1;
fail:
    DestroyWindow(edit);
    return 0;
}

int main(void)
{
    static const int widths[] = {0, 1, 8, 54, 307, 640};
    LARGE_INTEGER freq;
    HWND parent;
    HFONT font;
    unsigned int i;
    int samples = 0;
    if (!QueryPerformanceFrequency(&freq)) return 1;
    parent = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 680, 80, NULL, NULL, GetModuleHandleW(NULL), NULL);
    font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       0, 0, DEFAULT_QUALITY, 0, L"Arial");
    if (!parent || !font) return 1;
    printf("case=hidden-multiline repeats=%d\n", N);
    for (i = 0; i < sizeof(widths)/sizeof(widths[0]); ++i)
    {
        int w = widths[i];
        if (!measure(parent,font,w,0,"short",short_text,0,freq.QuadPart) ||
            !measure(parent,font,w,0,"prompt",prompt,0,freq.QuadPart) ||
            !measure(parent,font,w,0,"alternate",prompt,1,freq.QuadPart) ||
            !measure(parent,font,w,0,"token",token,0,freq.QuadPart) ||
            !measure(parent,font,w,ES_AUTOHSCROLL,"nowrap",prompt,0,freq.QuadPart))
        {
            printf("FAIL width=%d\n", w);
            return 1;
        }
        samples += 5;
    }
    DestroyWindow(parent);
    DeleteObject(font);
    printf("measurement=complete samples=%d\n", samples);
    return 0;
}
