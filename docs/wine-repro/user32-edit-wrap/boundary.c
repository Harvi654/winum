/* AI-assisted (Codex), original code. LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

static int sample(HWND parent, HFONT font, int mode, int delta, int advance)
{
    WCHAR text[97], copy[97];
    RECT rect;
    HWND edit;
    int i, requested = 24 * advance + delta;
    int first, next, lines, before;
    for (i = 0; i < 96; i++) text[i] = 'X';
    text[96] = 0;
    edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_MULTILINE, 0, 0, 1000, 500,
                           parent, NULL, GetModuleHandleW(NULL), NULL);
    if (!edit) return 0;
    SendMessageW(edit, WM_SETFONT, (WPARAM)font, FALSE);
    SendMessageW(edit, EM_GETRECT, 0, (LPARAM)&rect);
    if (mode != 1 && !SetWindowTextW(edit, text)) return 0;
    if (!mode)
    {
        if (!SetWindowPos(edit, NULL, 0, 0, 1000 - (rect.right - rect.left) + requested,
                          500, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)) return 0;
    }
    else
    {
        rect.right = rect.left + requested;
        SendMessageW(edit, mode == 3 ? EM_SETRECT : EM_SETRECTNP, 0, (LPARAM)&rect);
    }
    before = SendMessageW(edit, EM_LINELENGTH, 0, 0);
    SendMessageW(edit, EM_GETRECT, 0, (LPARAM)&rect);
    if (!SetWindowTextW(edit, text)) return 0;
    first = SendMessageW(edit, EM_LINELENGTH, 0, 0);
    next = SendMessageW(edit, EM_LINEINDEX, 1, 0);
    lines = SendMessageW(edit, EM_GETLINECOUNT, 0, 0);
    if (GetWindowTextW(edit, copy, 97) != 96 || wcscmp(copy, text)) return 0;
    printf("phase=m%d-%d advance=%d wanted=%d actual=%ld before=%d first=%d next=%d lines=%d\n",
           mode, delta + 1, advance, requested, rect.right - rect.left, before, first, next, lines);
    DestroyWindow(edit);
    return 1;
}

int main(void)
{
    HWND parent = CreateWindowW(L"STATIC", L"", WS_POPUP, 0, 0, 1000, 500, NULL, NULL, NULL, NULL);
    HFONT font = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             0, 0, DEFAULT_QUALITY, 0, L"Segoe UI");
    HDC dc;
    HGDIOBJ old;
    SIZE size;
    int i, j;
    if (!parent || !font || !(dc = GetDC(parent))) return 1;
    old = SelectObject(dc, font);
    if (!GetTextExtentPoint32W(dc, L"X", 1, &size) || size.cx < 2) return 1;
    SelectObject(dc, old);
    ReleaseDC(parent, dc);
    for (i = 0; i < 4; ++i)
        for (j = -1; j <= 1; ++j)
            if (!sample(parent, font, i, j, size.cx)) return 1;
    DestroyWindow(parent);
    DeleteObject(font);
    puts("measurement=complete samples=12");
    return 0;
}
