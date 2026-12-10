/*
 * MEASURE: how GDI and user32 handle control characters such as a
 * trailing carriage return in text drawn with common dialog fonts.
 * Written for Inventor (winum docs/wine-repro/gdi32-control-char-glyphs):
 * Inventor's option lists contain strings like L"Pan\r"; Windows shows
 * "Pan", Wine shows "Pan" followed by a box.
 *
 * Original code, AI-assisted (Claude); LGPL-2.1-or-later.
 * Build: x86_64-w64-mingw32-gcc -O1 -o control-char-measure-x64.exe control-char-measure.c -lgdi32 -luser32
 *        i686-w64-mingw32-gcc   -O1 -o control-char-measure-x86.exe control-char-measure.c -lgdi32 -luser32
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define W 256
#define H 48

static const WCHAR *fonts[] = {L"Tahoma", L"MS Shell Dlg", L"MS Shell Dlg 2", L"Segoe UI",
        L"Microsoft Sans Serif", L"Arial", L"Courier New"};
static const WCHAR chars[] = {0x0d, 0x0a, 0x09, 0x01, 0x1f, 0x7f, 0x200b, 0x200e, 0xfeff};

static DWORD *bits;

static void clear(HDC dc)
{
    PatBlt(dc, 0, 0, W, H, WHITENESS);
}

static unsigned int ink(void)
{
    unsigned int i, n = 0;
    for (i = 0; i < W * H; i++) if ((bits[i] & 0xffffff) != 0xffffff) n++;
    return n;
}

/* draws text with the given method and returns the inked pixel count; *right gets the rightmost inked column */
static unsigned int draw(HDC dc, int method, const WCHAR *s, int len, int *right)
{
    RECT r = {4, 4, W - 4, H - 4};
    unsigned int i, x, y;
    clear(dc);
    switch (method)
    {
    case 0: ExtTextOutW(dc, 4, 4, 0, NULL, s, len, NULL); break;
    case 1: DrawTextW(dc, s, len, &r, DT_SINGLELINE | DT_LEFT | DT_TOP | DT_NOPREFIX); break;
    case 2: DrawTextW(dc, s, len, &r, DT_LEFT | DT_TOP | DT_NOPREFIX); break;
    case 3: TabbedTextOutW(dc, 4, 4, s, len, 0, NULL, 0); break;
    }
    GdiFlush();
    *right = -1;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++)
            if ((bits[y * W + x] & 0xffffff) != 0xffffff && (int)x > *right) *right = x;
    i = ink();
    return i;
}

static const char *method_name[] = {"ExtTextOutW", "DrawTextW_singleline", "DrawTextW_multiline", "TabbedTextOutW"};

int main(void)
{
    BITMAPINFO bi;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bmp;
    unsigned int f, c;
    int m;

    setvbuf(stdout, NULL, _IONBF, 0);
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = W;
    bi.bmiHeader.biHeight = -H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    SelectObject(dc, bmp);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(0, 0, 0));
    printf("pointer_size=%u\n", (unsigned)sizeof(void *));

    for (f = 0; f < sizeof(fonts) / sizeof(fonts[0]); f++)
    {
        LOGFONTW lf;
        HFONT font, old;
        WCHAR face[LF_FACESIZE];
        char name[64], real[64];
        SIZE sz;

        memset(&lf, 0, sizeof(lf));
        lf.lfHeight = -13;
        lf.lfCharSet = DEFAULT_CHARSET;
        lstrcpyW(lf.lfFaceName, fonts[f]);
        font = CreateFontIndirectW(&lf);
        old = SelectObject(dc, font);
        GetTextFaceW(dc, LF_FACESIZE, face);
        WideCharToMultiByte(CP_UTF8, 0, fonts[f], -1, name, sizeof(name), NULL, NULL);
        WideCharToMultiByte(CP_UTF8, 0, face, -1, real, sizeof(real), NULL, NULL);
        printf("font[%s].face=%s\n", name, real);

        for (c = 0; c < sizeof(chars) / sizeof(chars[0]); c++)
        {
            WORD g1 = 0, g2 = 0;
            ABC abc;
            BOOL ok;
            DWORD r1 = GetGlyphIndicesW(dc, &chars[c], 1, &g1, GGI_MARK_NONEXISTING_GLYPHS);
            DWORD r2 = GetGlyphIndicesW(dc, &chars[c], 1, &g2, 0);
            memset(&abc, 0, sizeof(abc));
            ok = GetCharABCWidthsW(dc, chars[c], chars[c], &abc);
            GetTextExtentPoint32W(dc, &chars[c], 1, &sz);
            printf("font[%s].U+%04X glyph_marked=%lu:0x%04x glyph=%lu:0x%04x abc=%d:%d,%u,%d extent=%ld\n",
                    name, chars[c], r1, g1, r2, g2, ok, abc.abcA, abc.abcB, abc.abcC, sz.cx);
        }

        /* Is glyph 0 (the font's .notdef) drawn with ink, and are missing
         * characters that are not control characters drawn? */
        {
            static const WCHAR probes[] = {0x0d, 0x0378, 0xe000, 0x0001, 0x0a, 0x09, 0x0b, 0x0c, 0x1c, 0x1d, 0x1e, 0x1f, 0x7f, 0x85, 0x2028, 0x2029};
            WORD g0 = 0, gi = 0;
            unsigned int k, n;
            clear(dc);
            ExtTextOutW(dc, 4, 4, ETO_GLYPH_INDEX, NULL, (const WCHAR *)&g0, 1, NULL);
            GdiFlush();
            printf("font[%s].glyph0_ink=%u\n", name, ink());
            for (k = 0; k < sizeof(probes) / sizeof(probes[0]); k++)
            {
                GetGlyphIndicesW(dc, &probes[k], 1, &gi, GGI_MARK_NONEXISTING_GLYPHS);
                clear(dc);
                ExtTextOutW(dc, 4, 4, 0, NULL, &probes[k], 1, NULL);
                GdiFlush();
                n = ink();
                printf("font[%s].alone.U+%04X glyph_marked=0x%04x ExtTextOutW_ink=%u\n", name, probes[k], gi, n);
            }
        }

        GetTextExtentPoint32W(dc, L"Pan", 3, &sz);
        printf("font[%s].extent.Pan=%ld\n", name, sz.cx);
        GetTextExtentPoint32W(dc, L"Pan\r", 4, &sz);
        printf("font[%s].extent.Pan_CR=%ld\n", name, sz.cx);

        for (m = 0; m < 4; m++)
        {
            int right_plain, right_cr;
            unsigned int ink_plain = draw(dc, m, L"Pan", 3, &right_plain);
            unsigned int ink_cr = draw(dc, m, L"Pan\r", 4, &right_cr);
            printf("font[%s].%s ink_Pan=%u ink_Pan_CR=%u right_Pan=%d right_Pan_CR=%d same=%s\n", name,
                    method_name[m], ink_plain, ink_cr, right_plain, right_cr,
                    ink_plain == ink_cr && right_plain == right_cr ? "yes" : "no");
        }
        SelectObject(dc, old);
        DeleteObject(font);
    }
    DeleteDC(dc);
    DeleteObject(bmp);
    return 0;
}
