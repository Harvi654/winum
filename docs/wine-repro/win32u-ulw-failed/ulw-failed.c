/* What is left of a layered window if UpdateLayeredWindow() can't use its source? And parts and mappings that it can use.
 *
 *   ulw-failed.exe windows       reads the screen itself, for Windows
 *   ulw-failed.py COMMAND...     answers with the colors on the screen of an X server, for a compositor that runs in it
 *
 * Each case shows a window of 100x100 in red. Then one more call: another place, 140x120, and a source that is wrong in some way or drawn in an
 * unusual one. Printed: the result, GetLastError(), what the window's rectangle is then, and the color at five points.
 * Nothing is judged here, the numbers of Windows are what counts. Don't cover the gray window.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../common/watchdog.h"

static HWND base, layered, source;
static BOOL windows;
static const POINT points[] = {{5, 5}, {90, 90}, {25, 135}, {150, 60}, {165, 145}};

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_PAINT && hwnd == base)
    {
        static const RECT marker = {0, 0, 16, 16};
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint( hwnd, &ps );
        HBRUSH brush = CreateSolidBrush( RGB(250, 250, 0) );
        FillRect( hdc, &marker, brush );
        DeleteObject( brush );
        EndPaint( hwnd, &ps );
        return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void pump( DWORD ms )
{
    DWORD start = GetTickCount();
    MSG msg;
    do { while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg ); Sleep( 5 ); } while (GetTickCount() - start < ms);
}

static const char *name_of( COLORREF color )
{
    static const struct { COLORREF color; const char *name; } names[] =
    {
        {RGB(250, 0, 0), "red"}, {RGB(0, 200, 0), "green"}, {RGB(0, 0, 220), "blue"}, {RGB(120, 120, 120), "-"}, {0, "black"},
        {RGB(255, 255, 255), "white"},
    };
    static char text[8][16];
    static int next;
    int i;
    for (i = 0; i < 6; i++)
        if (abs( GetRValue( color ) - GetRValue( names[i].color ) ) < 12 && abs( GetGValue( color ) - GetGValue( names[i].color ) ) < 12 &&
            abs( GetBValue( color ) - GetBValue( names[i].color ) ) < 12) return names[i].name;
    next = (next + 1) % 8;
    sprintf( text[next], "%06lx", color );
    return text[next];
}

/* the points are relative to 100,60 in the base window */
static void print_colors(void)
{
    unsigned int i;
    if (windows)
    {
        POINT origin = {100, 60};
        HDC screen = GetDC( 0 ), hdc = CreateCompatibleDC( screen );
        HBITMAP bitmap = CreateCompatibleBitmap( screen, 200, 200 );
        HGDIOBJ old = SelectObject( hdc, bitmap );
        ClientToScreen( base, &origin );
        BitBlt( hdc, 0, 0, 200, 200, screen, origin.x, origin.y, SRCCOPY | CAPTUREBLT );
        for (i = 0; i < 5; i++) printf( " %s", name_of( GetPixel( hdc, points[i].x, points[i].y ) ) );
        SelectObject( hdc, old );
        DeleteObject( bitmap );
        DeleteDC( hdc );
        ReleaseDC( 0, screen );
    }
    else
    {
        unsigned int colors[5] = {1, 1, 1, 1, 1};
        char line[128];
        printf( "\nPIXELS" );
        for (i = 0; i < 5; i++) printf( " %ld,%ld", points[i].x + 100, points[i].y + 60 );
        printf( "\n" );
        fflush( stdout );
        if (!fgets( line, sizeof(line), stdin ) ||
            sscanf( line, "%x %x %x %x %x", &colors[0], &colors[1], &colors[2], &colors[3], &colors[4] ) != 5) printf( "INVALID no colors\n" );
        for (i = 0; i < 5; i++) printf( " %s", name_of( RGB( colors[i] >> 16, colors[i] >> 8, colors[i] ) ) );
    }
    printf( "\n" );
    fflush( stdout );
}

/* a bitmap of the size, the left half in one color and the right one in another */
static HDC create_source( int width, int height, DWORD left, DWORD right )
{
    BITMAPINFO info = {{sizeof(info.bmiHeader), width, -height, 1, 32, BI_RGB}};
    HDC hdc = CreateCompatibleDC( 0 );
    DWORD *bits;
    HBITMAP bitmap = CreateDIBSection( 0, &info, DIB_RGB_COLORS, (void **)&bits, NULL, 0 );
    int x, y;
    for (y = 0; y < height; y++) for (x = 0; x < width; x++) bits[y * width + x] = x < width / 2 ? left : right;
    SelectObject( hdc, bitmap );
    return hdc;
}

static void delete_source( HDC hdc )
{
    HGDIOBJ bitmap = GetCurrentObject( hdc, OBJ_BITMAP );
    DeleteDC( hdc );
    DeleteObject( bitmap );
}

#define RED 0xfffa0000
#define GREEN 0xff00c800
#define BLUE 0xff0000dc

enum { BASELINE, DELETED, NOT_A_DC, GONE_WINDOW, NO_SOURCE, NO_SOURCE_NO_SIZE, SMALL, NEGATIVE, OUTSIDE, DIRTY, DIRTY_SHIFTED, DIRTY_OUTSIDE, VIEWPORT, SCALED, MIRRORED,
       HALF_ALPHA, ZERO_SIZE, WINDOW_DC, OUTSIDE_MOVED, OUTSIDE_LARGER, OUTSIDE_WINDOW_DC, COUNT };
static const char *names[COUNT] = {"nothing more", "a DC that was deleted", "a bitmap in place of a DC", "the DC of a window that is gone", "no source, a size", "no source, no size",
    "a source of 60x60", "source from -20,-20", "source from 500,500", "a dirty part, same size", "a dirty part, source from 20,0", "a dirty part outside", "source with a viewport",
    "source with a scale of 2", "source with LAYOUT_RTL", "source with alpha 128", "a size of 0x0", "the DC of a window",
    "as 11, and moved", "as 11, and larger", "as 11, from the DC of a window"};

static void run( int number )
{
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    HDC first = create_source( 100, 100, RED, RED ), second = create_source( 180, 160, GREEN, BLUE ), third = 0, hdc = second;
    UPDATELAYEREDWINDOWINFO info = {sizeof(info)};
    POINT at = {100, 60}, zero = {0, 0}, to, from = {0, 0};
    SIZE size = {100, 100};
    RECT rect, dirty = {20, 20, 95, 95};
    BOOL ret = TRUE, use_dirty = FALSE;
    DWORD error = 0;
    HWND gone;

    ClientToScreen( base, &at );
    layered = CreateWindowExA( WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, "ulw-failed", "layered", WS_POPUP, at.x, at.y, 100, 100, base, 0, 0, 0 );
    UpdateLayeredWindow( layered, 0, &at, &size, first, &zero, 0, &blend, ULW_ALPHA );
    ShowWindow( layered, SW_SHOWNA );
    pump( 150 );

    to.x = at.x + 20;
    to.y = at.y + 20;
    size.cx = 140;
    size.cy = 120;
    switch (number)
    {
    case DELETED: hdc = CreateCompatibleDC( 0 ); DeleteDC( hdc ); break;
    case NOT_A_DC: hdc = (HDC)GetCurrentObject( first, OBJ_BITMAP ); break;
    case GONE_WINDOW:
        gone = CreateWindowExA( 0, "ulw-failed", "gone", WS_POPUP, 0, 0, 200, 200, 0, 0, 0, 0 );
        hdc = GetDC( gone );
        DestroyWindow( gone );
        break;
    case NO_SOURCE: hdc = 0; break;
    case NO_SOURCE_NO_SIZE: hdc = 0; break;
    case SMALL: hdc = third = create_source( 60, 60, GREEN, BLUE ); break;
    case NEGATIVE: from.x = from.y = -20; break;
    case OUTSIDE: from.x = from.y = 500; break;
    case DIRTY_SHIFTED: from.x = 20; /* fall through */
    case DIRTY: use_dirty = TRUE; to = at; size.cx = size.cy = 100; break;
    case DIRTY_OUTSIDE: use_dirty = TRUE; to = at; size.cx = size.cy = 100; SetRect( &dirty, 200, 200, 220, 220 ); break;
    case OUTSIDE_MOVED: use_dirty = TRUE; size.cx = size.cy = 100; SetRect( &dirty, 200, 200, 220, 220 ); break;
    case OUTSIDE_LARGER: use_dirty = TRUE; to = at; SetRect( &dirty, 200, 200, 220, 220 ); break;
    case OUTSIDE_WINDOW_DC: use_dirty = TRUE; to = at; size.cx = size.cy = 100; SetRect( &dirty, 200, 200, 220, 220 ); hdc = GetDC( source ); break;
    case VIEWPORT: SetViewportOrgEx( hdc, 30, 0, NULL ); break;
    case SCALED: SetMapMode( hdc, MM_ANISOTROPIC ); SetWindowExtEx( hdc, 1, 1, NULL ); SetViewportExtEx( hdc, 2, 2, NULL ); break;
    case MIRRORED: SetLayout( hdc, LAYOUT_RTL ); break;
    case HALF_ALPHA: hdc = third = create_source( 180, 160, 0x80006400, 0x8000006e ); break;
    case ZERO_SIZE: size.cx = size.cy = 0; break;
    case WINDOW_DC: hdc = GetDC( source ); break;
    }
    SetLastError( 0xdeadbeef );
    if (number == NO_SOURCE_NO_SIZE) ret = UpdateLayeredWindow( layered, 0, &to, NULL, 0, NULL, 0, &blend, ULW_ALPHA );
    else if (use_dirty)
    {
        info.pptDst = &to;
        info.psize = &size;
        info.hdcSrc = hdc;
        info.pptSrc = &from;
        info.pblend = &blend;
        info.dwFlags = ULW_ALPHA;
        info.prcDirty = &dirty;
        ret = UpdateLayeredWindowIndirect( layered, &info );
    }
    else if (number) ret = UpdateLayeredWindow( layered, 0, &to, &size, hdc, &from, 0, &blend, ULW_ALPHA );
    error = GetLastError();
    pump( 250 );
    GetWindowRect( layered, &rect );
    printf( "%2d %-32s ret %d error %s", number, names[number], ret, error == 0xdeadbeef ? "none" : "" );
    if (error != 0xdeadbeef) printf( "%lu", error );
    printf( ", at %ld,%ld %ldx%ld:", rect.left - at.x, rect.top - at.y, rect.right - rect.left, rect.bottom - rect.top );
    print_colors();
    if (number == WINDOW_DC || number == OUTSIDE_WINDOW_DC) ReleaseDC( source, hdc );
    DestroyWindow( layered );
    delete_source( first );
    delete_source( second );
    if (third) delete_source( third );
    pump( 50 );
}

int main( int argc, char **argv )
{
    WNDCLASSA class = {0, proc};
    int i;

    start_watchdog( 50 );
    windows = argc > 1 && !strcmp( argv[1], "windows" );
    class.hInstance = GetModuleHandleA( NULL );
    class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
    class.hbrBackground = CreateSolidBrush( RGB(120, 120, 120) );
    class.lpszClassName = "ulw-failed";
    RegisterClassA( &class );
    source = CreateWindowExA( WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "ulw-failed", "source", WS_POPUP | WS_VISIBLE, 500, 50, 180, 160, 0, 0, 0, 0 );
    base = CreateWindowExA( WS_EX_TOPMOST, "ulw-failed", "ulw-failed", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 60, 420, 320, 0, 0, 0, 0 );
    SetForegroundWindow( base );
    pump( 600 );
    for (i = 0; i < COUNT; i++) run( i );
    printf( "END %d cases\n", COUNT );
    return 0;
}
