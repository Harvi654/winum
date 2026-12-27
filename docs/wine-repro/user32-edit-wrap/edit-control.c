/* Original MEASURE probe, AI-assisted (Codex). LGPL-2.1-or-later. */
#define main long_probe_main
#include "edit-long.c"
#undef main
#undef RUN

int main(void)
{
    static const WCHAR tail[] = L"Choose a test point or select an object for dimensioning.";
    static const WCHAR pads[] = { 'X', 1, 0x1f, 0x7f, 1, 1 };
    static const char *names[] = { "ascii", "soh", "us", "del", "mixed", "again" };
    WCHAR text[558];
    LARGE_INTEGER freq;
    HWND parent;
    HFONT font;
    unsigned int i, j;
    if (!QueryPerformanceFrequency(&freq)) return 1;
    parent = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 1000, 1000, NULL, NULL, GetModuleHandleW(NULL), NULL);
    font = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       0, 0, DEFAULT_QUALITY, 0, L"Segoe UI");
    if (!parent || !font) return 1;
    for (i = 0; i < ARRAYSIZE(pads); i++)
    {
        for (j = 0; j < 500; j++) text[j] = i == 4 && j % 32 == 31 ? L'A' : pads[i];
        for (; j < 557; j++) text[j] = tail[(j-500) % (ARRAYSIZE(tail)-1)];
        text[557] = 0;
        if (!measure(parent, font, freq.QuadPart, names[i], text, 0, 0, 1)) return 1;
    }
    DestroyWindow(parent);
    DeleteObject(font);
    printf("measurement=complete samples=6\n");
    return 0;
}
