/*
 * What a layered window shows and where it takes the mouse after its size has changed or it was hidden.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 * layered-size.exe           measures by itself, for Windows
 * layered-size.exe driven    layered-size.py moves the mouse and looks at the screen, for Wine on Wayland
 *
 * The window is 12 wide (or -DWIDTH=5, 8, 9), at 400,100 above a blue one. Its picture is green, with a few columns of white with
 * alpha 3 at both sides. "ret" is 1 if each picture of the case was taken. Until 2026-12-29 it was that of one call only, of the first
 * one in case 21, and a mouse message at the neighbouring point counted too. Nothing is judged here, there are no expected values.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#ifndef WIDTH
#define WIDTH 12
#endif
#define EDGE (WIDTH / 5)
#define LEFT 400
#define TOP 100

static HWND main_window, window;
static int hits;
static POINT target;    /* in the window */

static LRESULT CALLBACK window_proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    if (hwnd == window && msg == WM_MOUSEMOVE && (short)LOWORD( lparam ) == target.x && (short)HIWORD( lparam ) == target.y) hits++;
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_ERASEBKGND)
    {
        HBRUSH brush = CreateSolidBrush( hwnd == main_window ? RGB( 0, 0, 160 ) : RGB( 0, 255, 0 ) );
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

/* a bitmap of the given height; the size is changed if it isn't 0 */
static BOOL picture( int bitmap_height, int height, BYTE alpha, const RECT *dirty )
{
    BITMAPINFO info = {{ sizeof(info.bmiHeader), WIDTH, -bitmap_height, 1, 32 }};
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA };
    SIZE size = { WIDTH, height };
    HDC screen = GetDC( 0 ), hdc = CreateCompatibleDC( screen );
    POINT origin = { 0, 0 };
    HBITMAP bitmap;
    DWORD *bits;
    int x, y;
    BOOL ret;

    bitmap = CreateDIBSection( screen, &info, 0, (void **)&bits, 0, 0 );
    for (y = 0; y < bitmap_height; y++)
        for (x = 0; x < WIDTH; x++) bits[y * WIDTH + x] = x < EDGE || x >= WIDTH - EDGE ? 0x03030303 : 0xff00ff00;
    SelectObject( hdc, bitmap );
    if (dirty)
    {
        UPDATELAYEREDWINDOWINFO update = { sizeof(update), 0, 0, height ? &size : 0, hdc, &origin, 0, &blend,
                                           ULW_ALPHA, dirty };
        ret = UpdateLayeredWindowIndirect( window, &update );
    }
    else ret = UpdateLayeredWindow( window, 0, 0, height ? &size : 0, hdc, &origin, 0, &blend, ULW_ALPHA );
    DeleteDC( hdc );
    DeleteObject( bitmap );
    ReleaseDC( 0, screen );
    return ret;
}

static void create( int height )
{
    window = CreateWindowExA( WS_EX_LAYERED | WS_EX_TOOLWINDOW, "layered-size", "", WS_POPUP, LEFT, TOP, WIDTH, height,
                              main_window, 0, 0, 0 );
}

static void size( int height, UINT flags )
{
    SetWindowPos( window, 0, 0, 0, WIDTH, height, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER | flags );
}

static void show( BOOL visible )
{
    ShowWindow( window, visible ? SW_SHOWNA : SW_HIDE );
}

static const char *run( int number, BOOL *ret )
{
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 200, AC_SRC_ALPHA };
    RECT dirty = { 0, 0, WIDTH, 10 };

    *ret = TRUE;
    switch (number)
    {
    case 1:
        create( 600 ); show( TRUE ); *ret = picture( 600, 600, 255, NULL );
        return "picture 600, window 600";
    case 2:
        create( 10 ); show( TRUE ); *ret = picture( 10, 10, 255, NULL ); pump( 100 ); size( 600, 0 );
        return "picture 10, sized to 600";
    case 3:
        create( 10 ); show( TRUE ); *ret = picture( 10, 10, 255, NULL ); pump( 100 ); size( 600, 0 ); pump( 100 );
        *ret &= picture( 600, 0, 255, NULL );
        return "picture 10, sized to 600, picture 600 without a size";
    case 4:
        create( 10 ); show( TRUE ); *ret = picture( 10, 600, 255, NULL );
        return "bitmap 10, size 600";
    case 5:
        create( 600 ); show( TRUE ); *ret = picture( 10, 0, 255, NULL );
        return "window 600, bitmap 10 without a size";
    case 6:
        create( 600 ); SetLayeredWindowAttributes( window, 0, 200, LWA_ALPHA ); show( TRUE );
        return "attributes, window 600";
    case 7:
        create( 10 ); SetLayeredWindowAttributes( window, 0, 200, LWA_ALPHA ); show( TRUE ); pump( 100 ); size( 600, 0 );
        return "attributes, sized from 10 to 600";
    case 8:
        create( 10 ); *ret = picture( 10, 10, 255, NULL ); size( 600, 0 ); show( TRUE );
        return "hidden: picture 10, sized to 600, then shown";
    case 9:
        create( 600 ); *ret = picture( 600, 600, 255, NULL ); show( TRUE );
        return "hidden: picture 600, then shown";
    case 10:
        create( 600 ); show( TRUE ); *ret = picture( 600, 600, 255, NULL ); pump( 100 ); show( FALSE ); pump( 100 ); show( TRUE );
        return "picture 600, hidden, shown";
    case 11:
        create( 10 ); show( TRUE ); *ret = picture( 10, 10, 255, NULL ); pump( 100 ); show( FALSE ); size( 600, 0 ); show( TRUE );
        return "picture 10, hidden, sized to 600, shown";
    case 12:
        create( 600 ); show( TRUE ); *ret = picture( 600, 600, 255, NULL ); pump( 100 ); size( 500, 0 );
        return "picture 600, sized to 500";
    case 13:
        create( 300 ); show( TRUE ); *ret = picture( 300, 300, 255, NULL ); pump( 100 ); size( 600, 0 );
        return "picture 300, sized to 600";
    case 14:
        create( 600 ); show( TRUE ); *ret = picture( 600, 600, 3, NULL );
        return "picture 600, alpha 3 for the whole window";
    case 15:
        create( 600 ); show( TRUE ); *ret = UpdateLayeredWindow( window, 0, 0, 0, 0, 0, 0, &blend, ULW_ALPHA );
        return "no picture, only alpha 200 for the whole window";
    case 16:
        create( 600 ); show( TRUE ); *ret = picture( 600, 600, 255, &dirty );
        return "picture 600, only 10 of it dirty";
    case 17:
        create( 10 ); *ret = picture( 10, 10, 255, NULL ); size( 600, SWP_SHOWWINDOW );
        return "hidden: picture 10, sized to 600 and shown at once";
    case 18:
        create( 10 ); *ret = picture( 10, 10, 255, NULL ); size( 600, 0 ); *ret &= picture( 600, 0, 255, NULL ); show( TRUE );
        return "hidden: picture 10, sized to 600, picture 600 without a size, then shown";
    case 19:
        create( 600 ); show( TRUE ); *ret = picture( 600, 600, 255, NULL ); pump( 100 ); size( 10, 0 ); pump( 100 ); size( 600, 0 );
        return "picture 600, sized to 10 and back";
    case 20:
        create( 600 ); *ret = picture( 600, 600, 255, NULL ); size( 10, 0 ); size( 600, 0 ); show( TRUE );
        return "hidden: picture 600, sized to 10 and back, then shown";
    case 21:
        create( 10 ); *ret = picture( 10, 10, 255, NULL ); size( 600, 0 ); show( TRUE ); pump( 100 );
        *ret &= picture( 600, 0, 255, NULL );
        return "hidden: picture 10, sized to 600, shown, picture 600 without a size";
    case 22:
        create( 600 ); show( TRUE );
        return "no picture at all";
    }
    return NULL;
}

/* the rows of the middle column that are green or white; everything else is the window below */
static void print_rows( void )
{
    HDC screen = GetDC( 0 ), hdc = CreateCompatibleDC( screen );
    HBITMAP bitmap = CreateCompatibleBitmap( screen, 1, 620 );
    int y, start = 0;
    char last = 0;

    SelectObject( hdc, bitmap );
    BitBlt( hdc, 0, 0, 1, 620, screen, LEFT + WIDTH / 2, TOP, SRCCOPY | CAPTUREBLT );
    printf( "rows:" );
    for (y = 0; y <= 620; y++)
    {
        COLORREF color = y < 620 ? GetPixel( hdc, 0, y ) : 0;
        char kind = y == 620 ? 0 : GetRValue( color ) > 100 && GetGValue( color ) > 100 ? 'w'
                    : GetGValue( color ) > 100 ? 'g' : GetBValue( color ) > 100 ? '-' : 'b';

        if (kind == last && y < 620) continue;
        if (last) printf( " %s %d-%d", last == 'w' ? "white" : last == 'g' ? "green" : last == '-' ? "below" : "dark", start, y );
        start = y;
        last = kind;
    }
    DeleteDC( hdc );
    DeleteObject( bitmap );
    ReleaseDC( 0, screen );
}

int main( int argc, char **argv )
{
    static const int heights[] = { 5, 100, 300, 580 };
    BOOL driven = argc > 1 && !strcmp( argv[1], "driven" ), ret;
    WNDCLASSA wc = { 0 };
    const char *name;
    int number, i, columns;

    SetProcessDPIAware();
    wc.lpfnWndProc = window_proc;
    wc.lpszClassName = "layered-size";
    wc.hCursor = LoadCursorA( 0, (const char *)IDC_ARROW );
    RegisterClassA( &wc );
    main_window = CreateWindowA( "layered-size", "layered-size", WS_OVERLAPPEDWINDOW, 50, 50, 600, 400, 0, 0, 0, 0 );
    ShowWindow( main_window, SW_MAXIMIZE );
    SetForegroundWindow( main_window );
    pump( 1500 );
    if (!driven) printf( "%dx%d, %d dpi\n", GetSystemMetrics( SM_CXSCREEN ), GetSystemMetrics( SM_CYSCREEN ),
                         GetDeviceCaps( GetDC( 0 ), LOGPIXELSX ) );

    for (number = 1; (name = run( number, &ret )); number++)
    {
        int middle[4], edge[4];
        RECT rect;

        pump( 300 );
        if (driven) printf( "SHOT %d %d\n", number, LEFT + WIDTH / 2 );
        else SetCursorPos( 900, 500 );
        fflush( stdout );
        pump( 300 );
        if (!driven) printf( "%2d ", number ), print_rows();
        for (columns = 0; columns < 2; columns++)
        {
            for (i = 0; i < 4; i++)
            {
                int x = LEFT + (columns ? 0 : WIDTH / 2), y = TOP + heights[i];

                target.x = x - LEFT;
                target.y = y - TOP;
                hits = 0;
                if (driven) printf( "AT %d %d\n", x, y );
                else
                {
                    SetCursorPos( 900, 500 );
                    pump( 30 );
                    hits = 0;
                    SetCursorPos( x + 1, y );
                    SetCursorPos( x, y );
                }
                fflush( stdout );
                pump( driven ? 160 : 60 );
                /* xdotool may need longer, a message that never comes stays away */
                if (driven && !hits) pump( 500 );
                (columns ? edge : middle)[i] = !!hits;
            }
        }
        GetWindowRect( window, &rect );
        printf( "%s| ret %d high %ld | mouse at 5,100,300,580: middle %d%d%d%d edge %d%d%d%d | %s\n",
                driven ? "END " : " ", ret, rect.bottom - rect.top, middle[0], middle[1], middle[2], middle[3], edge[0], edge[1], edge[2], edge[3], name );
        fflush( stdout );
        DestroyWindow( window );
        window = 0;
        pump( 80 );
    }
    if (driven) printf( "DONE\n" );
    return 0;
}
