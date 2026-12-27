/* Which window gets the mouse over the parts of a window that cannot be seen. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   shape-input.exe             moves the mouse itself, with SendInput()
 *   shape-input.exe external    prints "POINT x y" and waits for somebody else to move and click there. For Wine's drivers: SendInput() does not
 *                               go through them. The first POINTs find out where the compositor has put the window
 *
 * A big window, and on top of it windows of 160x100, one case after another. In each case the mouse moves to and clicks into the left half, which
 * is always visible, and into the right half, which the case hides in some way. "top" got it or "below" got it, for the move and the click.
 * INVALID and exit code 2 when a step fails, or a message comes to nobody.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define W 160
#define H 100
#define X 300
#define Y 200
#define KEY RGB( 255, 0, 255 )

static HWND below, top;
static HWND moved, clicked;
static POINT want, seen, offset;
static int external, invalid, count;

static void fail( const char *what )
{
    printf( "INVALID %s, error %lu\n", what, GetLastError() );
    fflush( stdout );
    invalid = 1;
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    POINT pt;

    switch (msg)
    {
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
        pt.x = (short)LOWORD( lparam );
        pt.y = (short)HIWORD( lparam );
        ClientToScreen( hwnd, &pt );
        seen = pt;
        /* a compositor may round */
        if (abs( pt.x - want.x ) > 1 || abs( pt.y - want.y ) > 1) break;
        if (msg == WM_MOUSEMOVE) moved = hwnd;
        else clicked = hwnd;
        return 0;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_ERASEBKGND:
    {
        RECT rect;
        HBRUSH brush = CreateSolidBrush( hwnd == below ? RGB( 0, 0, 128 ) : RGB( 0, 160, 0 ) );
        GetClientRect( hwnd, &rect );
        FillRect( (HDC)wparam, &rect, brush );
        DeleteObject( brush );
        if (hwnd != below && GetWindowLongW( hwnd, GWL_EXSTYLE ) & WS_EX_LAYERED)
        {
            rect.left = W / 2;
            brush = CreateSolidBrush( KEY );
            FillRect( (HDC)wparam, &rect, brush );
            DeleteObject( brush );
        }
        return 1;
    }
    }
    return DefWindowProcW( hwnd, msg, wparam, lparam );
}

static void pump( int ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    do
    {
        while (PeekMessageW( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageW( &msg );
        if ((int)(end - GetTickCount()) > 0) MsgWaitForMultipleObjects( 0, NULL, FALSE, 10, QS_ALLINPUT );
    } while ((int)(end - GetTickCount()) > 0);
}

static void own_input( int x, int y )
{
    INPUT input[3] = {{0}};

    if (!SetCursorPos( x - 3, y )) fail( "SetCursorPos" );
    pump( 30 );
    /* three to the right, without the acceleration of the pointer this is one step */
    if (!SetCursorPos( x, y )) fail( "SetCursorPos" );
    input[0].type = input[1].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    pump( 30 );
    if (SendInput( 2, input, sizeof(*input) ) != 2) fail( "SendInput" );
}

static const char *who( HWND hwnd )
{
    if (hwnd == top) return "top";
    if (hwnd == below) return "below";
    invalid = 1;
    return "NOBODY";
}

static void check( const char *name )
{
    int side;

    pump( 300 );  /* until it is on the screen */
    printf( "%-28s", name );
    for (side = 0; side < 2; side++)
    {
        DWORD start = GetTickCount();

        want.x = X + (side ? W * 3 / 4 : W / 4);
        want.y = Y + H / 2;
        moved = clicked = 0;
        if (external)
        {
            printf( "\nPOINT %ld %ld\n", want.x + offset.x, want.y + offset.y );
            fflush( stdout );
        }
        else own_input( want.x, want.y );
        while ((!moved || !clicked) && GetTickCount() - start < 1000) pump( 20 );
        printf( " %s: move=%s click=%s", side ? "right" : "left", who( moved ), who( clicked ) );
    }
    printf( "\n" );
    fflush( stdout );
    count++;
}

static void create( DWORD exstyle )
{
    if (!(top = CreateWindowExW( exstyle | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"shape", L"", WS_POPUP, X, Y, W, H, below, 0, 0, 0 ))) fail( "CreateWindowEx" );
}

static void region( int right )
{
    if (!SetWindowRgn( top, right ? CreateRectRgn( 0, 0, right, H ) : 0, TRUE )) fail( "SetWindowRgn" );
}

/* the left half has the alpha value left, the right half right */
static void per_pixel( BYTE left, BYTE right )
{
    BITMAPINFO info = { .bmiHeader = { .biSize = sizeof(BITMAPINFOHEADER), .biWidth = W, .biHeight = -H, .biPlanes = 1, .biBitCount = 32 }};
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    POINT pos = { X, Y }, src = { 0, 0 };
    SIZE size = { W, H };
    HDC hdc = CreateCompatibleDC( 0 );
    DWORD *bits;
    HBITMAP bitmap = CreateDIBSection( 0, &info, DIB_RGB_COLORS, (void **)&bits, 0, 0 );
    int i;

    for (i = 0; i < W * H; i++)
    {
        BYTE alpha = i % W < W / 2 ? left : right;
        bits[i] = (DWORD)alpha << 24 | alpha << 8;
    }
    SelectObject( hdc, bitmap );
    if (!UpdateLayeredWindow( top, 0, &pos, &size, hdc, &src, 0, &blend, ULW_ALPHA )) fail( "UpdateLayeredWindow" );
    DeleteDC( hdc );
    DeleteObject( bitmap );
}

static void show( void )
{
    ShowWindow( top, SW_SHOWNOACTIVATE );
    UpdateWindow( top );
}

static void done( void )
{
    DestroyWindow( top );
    pump( 100 );
}

int main( int argc, char **argv )
{
    WNDCLASSW cls = {0};

    external = argc > 1 && !strcmp( argv[1], "external" );
    cls.lpfnWndProc = proc;
    cls.lpszClassName = L"shape";
    cls.hCursor = LoadCursorW( 0, (const WCHAR *)IDC_ARROW );
    RegisterClassW( &cls );
    /* not the whole screen: Wine would confine the pointer, and Weston aborts when it then goes to a subsurface */
    if (!(below = CreateWindowExW( external ? 0 : WS_EX_TOPMOST, L"shape", L"below", WS_POPUP | WS_VISIBLE, 0, 0, 800, 600, 0, 0, 0, 0 ))) fail( "CreateWindowEx" );
    UpdateWindow( below );
    SetForegroundWindow( below );
    pump( 1000 );

    if (external)
    {
        POINT there = { GetSystemMetrics( SM_CXSCREEN ) / 2, GetSystemMetrics( SM_CYSCREEN ) / 2 };
        int i;

        /* more than once, a click can still move the window */
        for (i = 0; i < 3; i++)
        {
            seen.x = 0;
            there.x += 5;
            printf( "POINT %ld %ld\n", there.x, there.y );
            fflush( stdout );
            pump( 700 );
            if (!seen.x) fail( "the mouse does not come" );
            offset.x = there.x - seen.x;
            offset.y = there.y - seen.y;
        }
    }

    if (argc > 2 && !strcmp( argv[2], "between" ))
    {
        HWND between;

        /* a hidden window, so that the window below isn't the next one after the small one */
        if (!(between = CreateWindowExW( WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"shape", L"", WS_POPUP, X, Y, W, H, below, 0, 0, 0 ))) fail( "CreateWindowEx" );
        create( 0 ); region( W / 2 ); show();
        SetWindowPos( between, top, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE );
        if (GetWindow( top, GW_HWNDNEXT ) != between || GetWindow( between, GW_HWNDNEXT ) != below) fail( "the order is wrong" );
        check( "region, hidden one between" );
        done();
        printf( "%d cases measured\n", count );
        return invalid ? 2 : 0;
    }

    create( 0 ); show(); check( "plain" );
    region( W / 2 ); check( "region, set while shown" );
    region( W ); check( "region, made whole" );
    region( W / 2 ); pump( 200 ); region( 0 ); check( "region, taken away" );
    done();

    create( 0 ); region( W / 2 ); show(); check( "region, set before shown" );
    SetWindowPos( top, 0, X, Y, W, H + 20, SWP_NOZORDER | SWP_NOACTIVATE ); check( "region, window made higher" );
    SetWindowPos( top, 0, X + W / 4, Y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE ); pump( 200 );
    SetWindowPos( top, 0, X, Y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE ); check( "region, window moved" );
    ShowWindow( top, SW_HIDE ); pump( 200 ); show(); check( "region, hidden and shown" );
    done();

    create( WS_EX_LAYERED ); per_pixel( 255, 255 ); show(); check( "alpha 255 and 255" );
    per_pixel( 255, 0 ); check( "alpha 255 and 0" );
    per_pixel( 255, 1 ); check( "alpha 255 and 1" );
    region( W / 2 ); per_pixel( 255, 255 ); check( "alpha 255, region" );
    done();

    create( WS_EX_LAYERED );
    if (!SetLayeredWindowAttributes( top, KEY, 0, LWA_COLORKEY )) fail( "SetLayeredWindowAttributes" );
    show(); check( "color key" );
    done();

    create( WS_EX_LAYERED );
    if (!SetLayeredWindowAttributes( top, 0, 128, LWA_ALPHA )) fail( "SetLayeredWindowAttributes" );
    show(); check( "whole window, alpha 128" );
    if (!SetLayeredWindowAttributes( top, 0, 0, LWA_ALPHA )) fail( "SetLayeredWindowAttributes" );
    check( "whole window, alpha 0" );
    done();

    create( WS_EX_LAYERED | WS_EX_TRANSPARENT );
    if (!SetLayeredWindowAttributes( top, 0, 255, LWA_ALPHA )) fail( "SetLayeredWindowAttributes" );
    show(); check( "layered and transparent" );
    done();

    printf( "%d cases measured\n", count );
    return invalid ? 2 : 0;
}
