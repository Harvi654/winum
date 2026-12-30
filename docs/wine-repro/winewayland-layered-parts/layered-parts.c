/* What is seen of a layered window and where it takes the mouse, after a second picture, in narrow parts, and after changes
 * of the window. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * layered-parts.exe                     measures by itself, for Windows
 * layered-parts.exe driven [FROM TO]    layered-parts.py moves the mouse and looks at the screen, for Wine on Wayland
 *
 * The window is at 400,100 above a blue one, its pictures are green. Each case is looked at in some points. For each point
 * there is what is seen, g green, - the window below, ? another color with its value, and 1 or 0 for the mouse: 1 only if
 * the window itself got WM_MOUSEMOVE with exactly this point. Nothing is judged here, there are no expected values. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/watchdog.h"

#define LEFT 400
#define TOP 100
#define GREEN 0xff00ff00
#define LAST 54
#ifndef ULW_EX_NORESIZE
#define ULW_EX_NORESIZE 8
#endif

static HWND main_window, window, source;
static POINT points[12], got;
static int count;
static BYTE window_alpha = 255;
static char returned[256];

static LRESULT CALLBACK window_proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    if (hwnd == window && msg == WM_MOUSEMOVE)
    {
        got.x = (short)LOWORD( lparam );
        got.y = (short)HIWORD( lparam );
    }
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_CLOSE)
    {
        printf( "\nINVALID, a window was closed\n" );
        fflush( stdout );
        ExitProcess( 3 );
    }
    if (msg == WM_ERASEBKGND)
    {
        HBRUSH brush = CreateSolidBrush( hwnd == source ? RGB( 0, 255, 0 ) : RGB( 0, 0, 160 ) );
        RECT rect;

        GetClientRect( hwnd, &rect );
        FillRect( (HDC)wparam, &rect, brush );
        DeleteObject( brush );
        return 1;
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

/* every call is written down, with its error */
static void note( const char *name, BOOL ret )
{
    DWORD error = GetLastError();

    if (ret) sprintf( returned + strlen( returned ), " %s 1", name );
    else sprintf( returned + strlen( returned ), " %s 0 error %lu", name, error );
}

/* one color; size: is the size given, dirty: only this part */
static void picture( int width, int height, DWORD color, BOOL size, const RECT *dirty, DWORD flags )
{
    BITMAPINFO info = {{ sizeof(info.bmiHeader), width, -height, 1, 32 }};
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, window_alpha, AC_SRC_ALPHA };
    SIZE new_size = { width, height };
    HDC screen = GetDC( 0 ), hdc = CreateCompatibleDC( screen );
    POINT origin = { 0, 0 };
    UPDATELAYEREDWINDOWINFO update = { sizeof(update), 0, 0, size ? &new_size : 0, hdc, &origin, 0, &blend, ULW_ALPHA | flags, dirty };
    HBITMAP bitmap;
    DWORD *bits;
    int i;

    bitmap = CreateDIBSection( screen, &info, 0, (void **)&bits, 0, 0 );
    for (i = 0; i < width * height; i++) bits[i] = color;
    SelectObject( hdc, bitmap );
    SetLastError( 0 );
    if (dirty || flags) note( "indirect", UpdateLayeredWindowIndirect( window, &update ) );
    else note( "update", UpdateLayeredWindow( window, 0, 0, size ? &new_size : 0, hdc, &origin, 0, &blend, ULW_ALPHA ) );
    DeleteDC( hdc );
    DeleteObject( bitmap );
    ReleaseDC( 0, screen );
}

static void create( int width, int height, BOOL visible )
{
    window = CreateWindowExA( WS_EX_LAYERED | WS_EX_TOOLWINDOW, "layered-parts", "", WS_POPUP, LEFT, TOP, width, height, main_window, 0, 0, 0 );
    if (visible) ShowWindow( window, SW_SHOWNA );
}

static void size( int width, int height )
{
    SetWindowPos( window, 0, 0, 0, width, height, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER );
}

static void look( int x, int y )
{
    points[count].x = x;
    points[count++].y = y;
}

static void look_rows( int width, int last )
{
    int rows[] = { 1, 100, last }, i;

    for (i = 0; i < 3; i++)
    {
        look( 0, rows[i] );
        if (width > 1) look( width - 1, rows[i] );
    }
    look( width, 1 );
    look( 0, last + 1 );
}

/* the size of the window comes first, then a second picture with its size, as Inventor does it */
static void grow( int width, int height, DWORD color )
{
    create( width, 3, TRUE );
    picture( width, 3, GREEN, TRUE, NULL, 0 );
    pump( 100 );
    size( width, height );
    picture( width, height, color, TRUE, NULL, 0 );
}

static const char *run( int number )
{
    static const int widths[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 16, 17 };
    static const int parts[][2] = {{ 0, 1 }, { 0, 8 }, { 1, 3 }, { 5, 3 }, { 7, 1 }, { 7, 2 }, { 8, 8 }, { 13, 5 }};
    /* alpha of the picture and of the window: where does nothing remain of both? */
    static const BYTE alphas[][2] = {{ 3, 3 }, { 3, 84 }, { 3, 85 }, { 3, 128 }, { 1, 254 }, { 255, 1 }, { 255, 0 }};
    static const DWORD colors[] = { 0x00000000, 0x01000100, 0x03000300, GREEN };
    BLENDFUNCTION half = { AC_SRC_OVER, 0, 128, AC_SRC_ALPHA };
    static char name[128];
    POINT place = { LEFT + 20, TOP };
    SIZE full = { 200, 200 };
    POINT origin = { 0, 0 };
    RECT dirty;
    HDC hdc;
    int i;

    returned[0] = count = 0;
    if (number <= 12)
    {
        i = widths[number - 1];
        grow( i, 600, GREEN );
        look_rows( i, 599 );
        sprintf( name, "%d wide, picture 3, sized to 600, picture 600", i );
        return name;
    }
    if (number >= 14 && number <= 16)
    {
        i = 113 + number;
        grow( 5, i, GREEN );
        look_rows( 5, i - 1 );
        sprintf( name, "5 wide, picture 3, sized to %d, picture %d", i, i );
        return name;
    }
    if (number >= 17 && number <= 24)
    {
        const int *part = parts[number - 17];
        create( 200, 200, TRUE );
        picture( 200, 200, 0, TRUE, NULL, 0 );
        pump( 100 );
        SetRect( &dirty, part[0], 0, part[0] + part[1], 200 );
        picture( 200, 200, GREEN, TRUE, &dirty, 0 );
        if (part[0]) look( part[0] - 1, 100 );
        look( part[0], 1 );
        look( part[0], 199 );
        look( part[0] + part[1] - 1, 100 );
        look( part[0] + part[1], 100 );
        look( 150, 100 );
        sprintf( name, "200 wide, transparent, then green with %d,%d wide dirty", part[0], part[1] );
        return name;
    }
    if (number >= 25 && number <= 28)
    {
        grow( 5, 600, colors[number - 25] );
        look_rows( 5, 599 );
        sprintf( name, "5 wide, picture 3, sized to 600, picture 600 with alpha %lu", colors[number - 25] >> 24 );
        return name;
    }

    if (number >= 48 && number <= 54)
    {
        const BYTE *alpha = alphas[number - 48];
        create( 12, 600, TRUE );
        window_alpha = alpha[1];
        picture( 12, 600, alpha[0] << 24 | alpha[0] << 8, TRUE, NULL, 0 );
        window_alpha = 255;
        look( 0, 1 );
        look( 6, 300 );
        look( 12, 1 );
        sprintf( name, "picture 600 with alpha %u, alpha %u for the window", alpha[0], alpha[1] );
        return name;
    }

    switch (number)
    {
    case 13:
        grow( 5, 600, GREEN );
        pump( 100 );
        size( 5, 3 );
        picture( 5, 3, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        size( 5, 600 );
        picture( 5, 600, GREEN, TRUE, NULL, 0 );
        look_rows( 5, 599 );
        return "5 wide, 3, 600, 3 and 600 again, always with a picture";
    case 29:
        create( 5, 3, TRUE );
        picture( 5, 3, GREEN, TRUE, NULL, 0 );
        SetWindowRgn( window, CreateRectRgn( 1, 0, 4, 600 ), TRUE );
        pump( 100 );
        size( 5, 600 );
        picture( 5, 600, GREEN, TRUE, NULL, 0 );
        look_rows( 5, 599 );
        look( 1, 300 );
        look( 3, 300 );
        return "5 wide, region from 1 to 4, picture 3, sized to 600, picture 600";
    case 30:
        create( 200, 200, TRUE );
        SetWindowRgn( window, CreateRectRgn( 5, 0, 8, 200 ), TRUE );
        picture( 200, 200, GREEN, TRUE, NULL, 0 );
        look( 4, 100 ); look( 5, 100 ); look( 7, 100 ); look( 8, 100 );
        return "200 wide, region from 5 to 8, picture";
    case 31:
    case 32:
        create( 12, 10, TRUE );
        picture( 12, 10, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        size( 12, 600 );
        pump( 100 );
        picture( 12, 600, GREEN, number == 32, NULL, 0 );
        look_rows( 12, 599 );
        return number == 31 ? "12 wide, picture 10, sized to 600, picture 600 without a size" : "the same with a size";
    case 33:
        create( 12, 600, TRUE );
        picture( 12, 600, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        SetLastError( 0 );
        note( "bad flags", UpdateLayeredWindow( window, 0, 0, &full, 0, 0, 0, &half, 0x100 ) );
        look_rows( 12, 599 );
        return "picture 600, then a call with bad flags";
    case 34:
    case 35:
        create( 12, 600, TRUE );
        picture( 12, 600, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        picture( 12, number == 34 ? 300 : 600, number == 34 ? 0 : GREEN, TRUE, NULL, ULW_EX_NORESIZE );
        look_rows( 12, 599 );
        return number == 34 ? "picture 600, then a transparent one of 300 with NORESIZE" : "the same with one of 600";
    case 36:
        create( 12, 600, TRUE );
        picture( 12, 600, GREEN, TRUE, NULL, 0 );
        for (i = 0; i < 3; i++)
        {
            pump( 100 );
            ShowWindow( window, SW_HIDE );
            pump( 100 );
            ShowWindow( window, SW_SHOWNA );
        }
        look_rows( 12, 599 );
        return "picture 600, hidden and shown three times";
    case 37:
        create( 12, 600, TRUE );
        picture( 12, 600, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        SetLastError( 0 );
        note( "place", UpdateLayeredWindow( window, 0, &place, 0, 0, 0, 0, 0, 0 ) );
        look( 0, 100 ); look( 19, 100 ); look( 20, 100 ); look( 31, 599 ); look( 32, 100 );
        return "picture 600, then only another place, 20 to the right";
    case 38:
        create( 12, 600, TRUE );
        picture( 12, 600, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        SetLastError( 0 );
        note( "alpha", UpdateLayeredWindow( window, 0, 0, 0, 0, 0, 0, &half, ULW_ALPHA ) );
        look_rows( 12, 599 );
        return "picture 600, then only alpha 128 for the window";
    case 39:
        create( 12, 600, TRUE );
        picture( 12, 600, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        SetLastError( 0 );
        note( "attributes", SetLayeredWindowAttributes( window, 0, 128, LWA_ALPHA ) );
        look_rows( 12, 599 );
        return "picture 600, then SetLayeredWindowAttributes";
    case 40:
    case 41:
        create( 12, 600, TRUE );
        picture( 12, 600, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        SetWindowLongA( window, GWL_EXSTYLE, WS_EX_TOOLWINDOW );
        SetWindowLongA( window, GWL_EXSTYLE, WS_EX_TOOLWINDOW | WS_EX_LAYERED );
        if (number == 41) picture( 12, 600, GREEN, TRUE, NULL, 0 );
        look_rows( 12, 599 );
        return number == 40 ? "picture 600, not layered and layered again" : "the same and a new picture";
    case 42:
        create( 12, 600, TRUE );
        picture( 12, 600, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        ShowWindow( window, SW_HIDE );
        picture( 12, 300, GREEN, TRUE, NULL, 0 );
        ShowWindow( window, SW_SHOWNA );
        look_rows( 12, 299 );
        return "picture 600, hidden, picture 300, shown";
    case 43:
    case 44:
        create( 12, 200, TRUE );
        picture( 12, 200, GREEN, TRUE, NULL, 0 );
        pump( 100 );
        size( 12, number == 43 ? 127 : 129 );
        pump( 100 );
        size( 12, 200 );
        look_rows( 12, 199 );
        return number == 43 ? "picture 200, sized to 127 and back" : "picture 200, sized to 129 and back";
    case 45:
    case 46:
        source = CreateWindowExA( WS_EX_TOOLWINDOW, "layered-parts", "", WS_POPUP, 100, 200, 200, 200, main_window, 0, 0, 0 );
        ShowWindow( source, SW_SHOWNA );
        pump( 300 );
        create( 200, 200, TRUE );
        hdc = GetDC( source );
        half.SourceConstantAlpha = 255;
        half.AlphaFormat = 0;
        if (number == 46) SetWindowPos( source, 0, 120, 200, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE );
        SetLastError( 0 );
        note( "update", UpdateLayeredWindow( window, 0, 0, &full, hdc, &origin, 0, &half, ULW_ALPHA ) );
        ReleaseDC( source, hdc );
        look( 0, 0 ); look( 199, 100 ); look( 100, 199 ); look( 200, 100 );
        return number == 45 ? "the source is the DC of a green window" : "the same, and that window has just moved";
    case 47:
        create( 12, 600, TRUE );
        look_rows( 12, 599 );
        return "no picture at all";
    }
    return NULL;
}

int main( int argc, char **argv )
{
    BOOL driven = argc > 1 && !strcmp( argv[1], "driven" );
    int number = argc > 2 ? atoi( argv[2] ) : 1, last = argc > 3 ? atoi( argv[3] ) : LAST, i;
    WNDCLASSA wc = { 0 };
    HDC screen;

    /* a case takes about 2 seconds on a fast machine */
    if (!driven) start_watchdog( 10 + 15 * max( 1, last - number + 1 ) );
    SetProcessDPIAware();
    wc.lpfnWndProc = window_proc;
    wc.lpszClassName = "layered-parts";
    wc.hCursor = LoadCursorA( 0, (const char *)IDC_ARROW );
    RegisterClassA( &wc );
    main_window = CreateWindowA( "layered-parts", "layered-parts", WS_OVERLAPPEDWINDOW, 50, 50, 600, 400, 0, 0, 0, 0 );
    ShowWindow( main_window, SW_MAXIMIZE );
    SetForegroundWindow( main_window );
    pump( 1500 );
    screen = GetDC( 0 );
    printf( "CASES %d %d %dx%d, %d dpi\n", number, last, GetSystemMetrics( SM_CXSCREEN ), GetSystemMetrics( SM_CYSCREEN ),
            GetDeviceCaps( screen, LOGPIXELSX ) );

    for (; number <= last; number++)
    {
        DWORD started = GetTickCount(), looked = 0;
        const char *name = run( number );
        char seen[12][16] = {{ 0 }};
        RECT rect;

        pump( 200 );
        if (driven)
        {
            printf( "SHOT %d", number );
            for (i = 0; i < count; i++) printf( " %ld,%ld", LEFT + points[i].x, TOP + points[i].y );
            printf( "\n" );
            fflush( stdout );
            pump( 300 );
        }
        else
        {
            HDC hdc = CreateCompatibleDC( screen );
            HBITMAP bitmap = CreateCompatibleBitmap( screen, 260, 620 );

            SetCursorPos( 900, 500 );
            pump( 100 );
            SelectObject( hdc, bitmap );
            BitBlt( hdc, 0, 0, 260, 620, screen, LEFT, TOP, SRCCOPY | CAPTUREBLT );
            for (i = 0; i < count; i++)
            {
                COLORREF color = GetPixel( hdc, points[i].x, points[i].y );

                if (color == RGB( 0, 255, 0 )) strcpy( seen[i], "g" );
                else if (color == RGB( 0, 0, 160 )) strcpy( seen[i], "-" );
                else sprintf( seen[i], "?%02x%02x%02x", GetRValue( color ), GetGValue( color ), GetBValue( color ) );
            }
            DeleteDC( hdc );
            DeleteObject( bitmap );
            looked = GetTickCount();
        }
        GetWindowRect( window, &rect );
        if (driven) printf( "RESULT %d", number );
        else printf( "%2d", number );
        if (!driven) printf( " |" );
        for (i = 0; i < count; i++)
        {
            int x = LEFT + points[i].x, y = TOP + points[i].y;

            if (!driven) SetCursorPos( 900, 500 );
            pump( driven ? 0 : 20 );
            got.x = got.y = -1;
            if (driven)
            {
                printf( "\nAT %d %d\n", x, y );
                fflush( stdout );
                pump( 130 );
                /* xdotool may need longer, a message that never comes stays away */
                if (got.x + rect.left != x || got.y + rect.top != y) pump( 400 );
                printf( "MOUSE %d", x == LEFT + points[i].x && got.x + rect.left == x && got.y + rect.top == y );
            }
            else
            {
                SetCursorPos( x, y );
                pump( 40 );
                printf( " %ld,%ld %s%d", points[i].x, points[i].y, seen[i], got.x + rect.left == x && got.y + rect.top == y );
            }
        }
        if (driven) printf( "\nEND %d", number );
        printf( " | window %ldx%ld |%s | %s", rect.right - rect.left, rect.bottom - rect.top, returned, name );
        if (!driven) printf( " | %lu + %lu ms", looked - started, GetTickCount() - looked );
        printf( "\n" );
        fflush( stdout );
        DestroyWindow( window );
        window = 0;
        if (source) DestroyWindow( source );
        source = 0;
        pump( 100 );
    }
    printf( "DONE\n" );
    return 0;
}
