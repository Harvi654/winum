/* Original MEASURE probe, AI-assisted (Codex). LGPL-2.1-or-later. */
#include <windows.h>
#include <usp10.h>
#include <stdio.h>
#include <wchar.h>

static int sample(HWND parent, HFONT font, unsigned int id, WCHAR ch)
{
    static const WCHAR tail[] = L"Choose a test point or select an object for dimensioning.";
    WCHAR text[558], face[LF_FACESIZE];
    HWND edit;
    HDC dc;
    HGDIOBJ old;
    SCRIPT_STRING_ANALYSIS ssa = NULL;
    SCRIPT_TABDEF tabs = {0};
    int widths[557] = {0}, fit = 0, sum = 0, i, limit, n, lines;
    RECT rect;
    SIZE extent;
    TEXTMETRICW tm;
    WORD glyph = 0;
    const SIZE *size;
    int ok = 0;
    edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_MULTILINE, 0, 0, 1000, 1000,
                           parent, NULL, GetModuleHandleW(NULL), NULL);
    if (!edit) return 0;
    SendMessageW(edit, WM_SETFONT, (WPARAM)font, FALSE);
    dc = GetDC(edit);
    if (!dc) { DestroyWindow(edit); return 0; }
    old = SelectObject(dc, font);
    for (i = 0; i < 500; ++i) text[i] = ch;
    for (; i < 557; ++i) text[i] = tail[(i-500) % (ARRAYSIZE(tail)-1)];
    text[557] = 0;
    if (!GetTextFaceW(dc, LF_FACESIZE, face) || !GetTextMetricsW(dc, &tm) ||
        !GetTextExtentPoint32W(dc, text, 24, &extent)) goto done;
    if (GetGlyphIndicesW(dc, text, 1, &glyph, GGI_MARK_NONEXISTING_GLYPHS) == GDI_ERROR) goto done;
    tabs.iScale = tm.tmAveCharWidth;
    if (ScriptStringAnalyse(dc, text, 557, 852, -1, SSA_TAB|SSA_GLYPHS|SSA_LINK|SSA_FALLBACK,
                            -1, NULL, NULL, NULL, &tabs, NULL, &ssa) != S_OK) goto done;
    size = ScriptString_pSize(ssa);
    if (!size || ScriptStringGetLogicalWidths(ssa, widths) != S_OK) goto done;
    SendMessageW(edit, EM_GETRECT, 0, (LPARAM)&rect);
    limit = rect.right - rect.left;
    while (fit < 557 && sum + widths[fit] <= limit) sum += widths[fit++];
    if (!SendMessageW(edit, WM_SETTEXT, 0, (LPARAM)text)) goto done;
    lines = SendMessageW(edit, EM_GETLINECOUNT, 0, 0);
    n = SendMessageW(edit, EM_LINELENGTH, 0, 0);
    if (n <= 0 || lines <= 0) goto done;
    printf("phase=f%u-%02x face=%ls dpi=%d avg=%ld glyph=%u gdi24=%ld ssa0=%d total=%ld "
           "format=%d fit=%d first=%d lines=%d", id, (unsigned int)ch, face,
           GetDeviceCaps(dc, LOGPIXELSX), tm.tmAveCharWidth, (unsigned int)glyph,
           extent.cx, widths[0], size->cx, limit, fit, n, lines);
    sum = 0;
    for (i = 0; i < 24; ++i) sum += widths[i];
    if (sum > 32 && sum < 990)
    {
        for (i = -1; i <= 1; ++i)
        {
            RECT trial = rect;
            trial.right = trial.left + sum + i;
            SendMessageW(edit, EM_SETRECTNP, 0, (LPARAM)&trial);
            SendMessageW(edit, EM_GETRECT, 0, (LPARAM)&trial);
            if (!SendMessageW(edit, WM_SETTEXT, 0, (LPARAM)text)) goto done;
            n = SendMessageW(edit, EM_LINELENGTH, 0, 0);
            if (n <= 0) goto done;
            printf(" w%d=%ld/%d", i+1, trial.right-trial.left, n);
        }
    }
    puts("");
    ok = 1;
done:
    if (ssa) ScriptStringFree(&ssa);
    SelectObject(dc, old);
    ReleaseDC(edit, dc);
    DestroyWindow(edit);
    return ok;
}

int main(void)
{
    static const WCHAR chars[] = { 'X', 1, 0x1f, 0x7f };
    static const WCHAR *names[] = { L"Segoe UI", L"Arial" };
    HWND parent = CreateWindowW(L"STATIC", L"", WS_POPUP, 0, 0, 1000, 1000, NULL, NULL, NULL, NULL);
    unsigned int i, j;
    if (!parent) return 1;
    for (i = 0; i < ARRAYSIZE(names); ++i)
    {
        HFONT font = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 0, 0, DEFAULT_QUALITY, 0, names[i]);
        if (!font) return 1;
        for (j = 0; j < ARRAYSIZE(chars); ++j)
            if (!sample(parent, font, i, chars[j])) return 1;
        DeleteObject(font);
    }
    DestroyWindow(parent);
    puts("measurement=complete samples=8");
    return 0;
}
