/* What is on the screen between the moment a window is shown and the first time it is painted? For Windows only, it reads the
 * screen. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * Each window is at 300,300, above a blue one that is painted. It paints itself green, but the program handles no messages for 300 ms after
 * the window was shown or changed, as a busy program does. Printed are the colors at one point after so many ms, and at last after
 * the painting. Nothing is judged here, there are no expected values. */
#include <windows.h>
#include <stdio.h>

enum erase { ERASE_DEFAULT, ERASE_NOTHING, ERASE_CLAIMED };

static HWND main_window;
static enum erase erase;
static int erased, painted;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    PAINTSTRUCT ps;
    HBRUSH brush;
    RECT rect;

    if (hwnd != main_window && msg == WM_ERASEBKGND)
    {
        erased++;
        if (erase == ERASE_NOTHING) return 0;
        if (erase == ERASE_CLAIMED) return 1;
    }
    if (hwnd != main_window && msg == WM_PAINT)
    {
        painted++;
        BeginPaint( hwnd, &ps );
        GetClientRect( hwnd, &rect );
        brush = CreateSolidBrush( RGB( 0, 255, 0 ) );
        FillRect( ps.hdc, &rect, brush );
        DeleteObject( brush );
        EndPaint( hwnd, &ps );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wparam, lparam );
}

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 3 );
    }
}

static const char *color( int x, int y )
{
    static char text[16];
    HDC screen = GetDC( 0 ), hdc = CreateCompatibleDC( screen );
    HBITMAP bitmap = CreateCompatibleBitmap( screen, 1, 1 );
    COLORREF color;

    SelectObject( hdc, bitmap );
    BitBlt( hdc, 0, 0, 1, 1, screen, x, y, SRCCOPY | CAPTUREBLT );
    color = GetPixel( hdc, 0, 0 );
    DeleteDC( hdc );
    DeleteObject( bitmap );
    ReleaseDC( 0, screen );
    if (color == RGB( 0, 0, 160 )) return "below";
    if (color == RGB( 0, 255, 0 )) return "painted";
    if (color == RGB( 255, 0, 0 )) return "brush";
    if (color == RGB( 255, 255, 0 )) return "picture";
    if (color == RGB( 255, 255, 255 )) return "white";
    if (!color) return "black";
    sprintf( text, "%02x%02x%02x", GetRValue( color ), GetGValue( color ), GetBValue( color ) );
    return text;
}

/* no messages are handled in the meantime */
static void watch( const char *what, int x, int y )
{
    static const DWORD times[] = { 0, 20, 50, 100, 200, 300 };
    DWORD start = GetTickCount();
    int i;

    printf( "  %s:", what );
    for (i = 0; i < ARRAYSIZE(times); i++)
    {
        while (GetTickCount() - start < times[i]) Sleep( 1 );
        printf( " %lu %s,", times[i], color( x, y ) );
    }
    printf( " %d erased, %d painted;", erased, painted );
    pump( 200 );
    printf( " later %s, %d erased, %d painted\n", color( x, y ), erased, painted );
    fflush( stdout );
}

static BOOL picture( HWND hwnd, int width, int height )
{
    BITMAPINFO info = {{ sizeof(info.bmiHeader), width, -height, 1, 32 }};
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    SIZE size = { width, height };
    HDC hdc = CreateCompatibleDC( 0 );
    POINT origin = { 0, 0 };
    HBITMAP bitmap;
    DWORD *bits;
    BOOL ret;
    int i;

    bitmap = CreateDIBSection( hdc, &info, 0, (void **)&bits, 0, 0 );
    for (i = 0; i < width * height; i++) bits[i] = 0xffffff00;
    SelectObject( hdc, bitmap );
    ret = UpdateLayeredWindow( hwnd, 0, 0, &size, hdc, &origin, 0, &blend, ULW_ALPHA );
    DeleteDC( hdc );
    DeleteObject( bitmap );
    return ret;
}

int main(void)
{
    static const struct
    {
        const char *name;
        BOOL brush;
        enum erase erase;
        DWORD style, ex_style;
        int layered;    /* 1: attributes before it is shown, 2: after, 3: picture before, 4: after, 5: nothing at all */
    } cases[] =
    {
        { "popup, brush", TRUE, ERASE_DEFAULT, WS_POPUP, 0 },
        { "popup, no brush", FALSE, ERASE_DEFAULT, WS_POPUP, 0 },
        { "popup, no brush, WM_ERASEBKGND returns 1", FALSE, ERASE_CLAIMED, WS_POPUP, 0 },
        { "popup, brush, WM_ERASEBKGND returns 0", TRUE, ERASE_NOTHING, WS_POPUP, 0 },
        { "caption, brush", TRUE, ERASE_DEFAULT, WS_OVERLAPPEDWINDOW, 0 },
        { "caption, no brush", FALSE, ERASE_DEFAULT, WS_OVERLAPPEDWINDOW, 0 },
        { "layered, attributes before it is shown, brush", TRUE, ERASE_DEFAULT, WS_POPUP, WS_EX_LAYERED, 1 },
        { "layered, attributes before it is shown, no brush", FALSE, ERASE_DEFAULT, WS_POPUP, WS_EX_LAYERED, 1 },
        { "layered, attributes after 100 ms, no brush", FALSE, ERASE_DEFAULT, WS_POPUP, WS_EX_LAYERED, 2 },
        { "layered, picture before it is shown", FALSE, ERASE_DEFAULT, WS_POPUP, WS_EX_LAYERED, 3 },
        { "layered, picture after 100 ms", FALSE, ERASE_DEFAULT, WS_POPUP, WS_EX_LAYERED, 4 },
        { "layered, nothing at all", FALSE, ERASE_DEFAULT, WS_POPUP, WS_EX_LAYERED, 5 },
        { "composited, no brush", FALSE, ERASE_DEFAULT, WS_POPUP, WS_EX_COMPOSITED },
    };
    WNDCLASSA wc = { 0, proc, 0, 0, GetModuleHandleA( NULL ), 0, LoadCursorA( 0, (const char *)IDC_ARROW ) };
    int i;

    SetProcessDPIAware();
    wc.lpszClassName = "main";
    wc.hbrBackground = CreateSolidBrush( RGB( 0, 0, 160 ) );
    RegisterClassA( &wc );
    wc.lpszClassName = "brush";
    wc.hbrBackground = CreateSolidBrush( RGB( 255, 0, 0 ) );
    RegisterClassA( &wc );
    wc.lpszClassName = "no brush";
    wc.hbrBackground = 0;
    RegisterClassA( &wc );
    main_window = CreateWindowA( "main", "first-show", WS_OVERLAPPEDWINDOW, 50, 50, 600, 400, 0, 0, 0, 0 );
    ShowWindow( main_window, SW_MAXIMIZE );
    SetForegroundWindow( main_window );
    pump( 1500 );
    SetCursorPos( 900, 200 );
    printf( "CASES %d\n", (int)ARRAYSIZE(cases) );

    for (i = 0; i < ARRAYSIZE(cases); i++)
    {
        HWND hwnd = CreateWindowExA( cases[i].ex_style | WS_EX_TOOLWINDOW, cases[i].brush ? "brush" : "no brush", "", cases[i].style,
                                     300, 300, 200, 200, main_window, 0, 0, 0 );
        int layered = cases[i].layered;

        erase = cases[i].erase;
        erased = painted = 0;
        printf( "%2d %s\n", i + 1, cases[i].name );
        if (layered == 1) SetLayeredWindowAttributes( hwnd, 0, 255, LWA_ALPHA );
        if (layered == 3 && !picture( hwnd, 200, 200 )) printf( "  INVALID no picture\n" );
        ShowWindow( hwnd, SW_SHOWNA );
        if (layered == 2 || layered == 4)
        {
            Sleep( 100 );
            printf( "  before that %s\n", color( 400, 400 ) );
            if (layered == 2) SetLayeredWindowAttributes( hwnd, 0, 255, LWA_ALPHA );
            else if (!picture( hwnd, 200, 200 )) printf( "  INVALID no picture\n" );
        }
        watch( "shown", 400, 400 );
        erased = painted = 0;
        SetWindowPos( hwnd, 0, 0, 0, 500, 400, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
        watch( "larger, the new part", 700, 600 );
        erased = painted = 0;
        ShowWindow( hwnd, SW_HIDE );
        pump( 200 );
        ShowWindow( hwnd, SW_SHOWNA );
        watch( "hidden and shown again", 400, 400 );
        DestroyWindow( hwnd );
        pump( 200 );
    }
    printf( "DONE\n" );
    return 0;
}
