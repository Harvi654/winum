/* Which window is found at a point, asked in three ways. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   hit-paths.exe [external] [GROUP]    GROUP: shapes | order | life, without it all of them
 *
 * For each point of each case: "at" is what WindowFromPoint() says, "move" and "click" which window gets the mouse there. Without "external" the program moves the mouse itself
 * with SetCursorPos() and SendInput(), with it it prints "POINT x y" and waits for somebody else to do it, see shape-input.c.
 * order: the windows from the top down as GetWindow() gives them, if it isn't top and below.
 *   top      the window that the case is about. It is over below, which owns it
 *   between  another window, in the order between the two
 *   nobody   the message came to none of them. That is a result, not a failure of the test
 * INVALID and exit code 2 if a step fails or the very first point gets nothing. Values are only printed, what is right is what Windows prints. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 160
#define H 100
#define X 300
#define Y 200
#define KEY RGB( 255, 0, 255 )
#define WM_SEEN (WM_APP + 1)

enum { BELOW = 1, TOP, BETWEEN };
struct point { int x, y; };

static HWND control, below, top, between;
static int external, invalid, count;
static int moved, clicked;
static POINT want, seen, offset;
static BOOL top_lets_through;
static HANDLE helper;

static void fail( const char *what )
{
    printf( "INVALID %s, error %lu\n", what, GetLastError() );
    fflush( stdout );
    invalid = 1;
}
#define ok( x ) do { if (!(x)) fail( #x ); } while (0)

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
        PostMessageW( (HWND)GetPropW( hwnd, L"control" ), WM_SEEN, MAKELONG( (ULONG_PTR)GetPropW( hwnd, L"id" ), msg == WM_LBUTTONDOWN ), MAKELPARAM( pt.x, pt.y ) );
        return 0;
    case WM_SEEN:
        seen.x = (short)LOWORD( lparam );
        seen.y = (short)HIWORD( lparam );
        /* a compositor may round */
        if (abs( seen.x - want.x ) > 1 || abs( seen.y - want.y ) > 1) return 0;
        if (HIWORD( wparam )) clicked = LOWORD( wparam );
        else moved = LOWORD( wparam );
        return 0;
    case WM_APP + 2:
        between = (HWND)wparam;
        return 0;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_NCHITTEST:
        if (hwnd == top && top_lets_through)
        {
            pt.x = (short)LOWORD( lparam );
            pt.y = (short)HIWORD( lparam );
            ScreenToClient( hwnd, &pt );
            if (pt.x >= W / 2) return HTTRANSPARENT;
        }
        break;
    case WM_ERASEBKGND:
    {
        RECT rect;
        HBRUSH brush = CreateSolidBrush( hwnd == top ? RGB( 0, 160, 0 ) : hwnd == below ? RGB( 0, 0, 128 ) : RGB( 160, 0, 0 ) );
        GetClientRect( hwnd, &rect );
        FillRect( (HDC)wparam, &rect, brush );
        DeleteObject( brush );
        if (hwnd == top && GetWindowLongW( hwnd, GWL_EXSTYLE ) & WS_EX_LAYERED)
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

static void set_id( HWND hwnd, int id, HWND to )
{
    ok( SetPropW( hwnd, L"id", (HANDLE)(ULONG_PTR)id ) && SetPropW( hwnd, L"control", to ) );
}

static void own_input( int x, int y )
{
    INPUT input[2] = {{0}};

    ok( SetCursorPos( x - 3, y ) );
    pump( 20 );
    ok( SetCursorPos( x, y ) );
    pump( 20 );
    input[0].type = input[1].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    ok( SendInput( 2, input, sizeof(*input) ) == 2 );
}

static const char *name_of( int id )
{
    return id == TOP ? "top" : id == BELOW ? "below" : id == BETWEEN ? "between" : "nobody";
}

/* From the top down, if it isn't the usual top and below. */
static void print_order( const char *when )
{
    char text[100] = "";
    HWND hwnd;

    for (hwnd = GetWindow( below, GW_HWNDFIRST ); hwnd; hwnd = GetWindow( hwnd, GW_HWNDNEXT ))
        if (hwnd == top || hwnd == below || (hwnd == between && hwnd)) sprintf( text + strlen( text ), " %s", name_of( hwnd == top ? TOP : hwnd == below ? BELOW : BETWEEN ) );
    if (strcmp( text, " top below" )) printf( "   order%s:%s\n", when, text );
}

/* The points are given from the corner of the place where top is now. */
static void check( const char *name, const struct point *points, int points_count )
{
    int i;

    pump( 250 );  /* until it is on the screen */
    printf( "%s\n", name );
    print_order( "" );
    for (i = 0; i < points_count; i++)
    {
        DWORD start = GetTickCount();
        RECT rect;
        HWND found;

        ok( GetWindowRect( top, &rect ) );
        want.x = rect.left + points[i].x;
        want.y = rect.top + points[i].y;
        found = WindowFromPoint( want );
        moved = clicked = 0;
        if (external)
        {
            printf( "POINT %ld %ld\n", want.x + offset.x, want.y + offset.y );
            fflush( stdout );
        }
        else own_input( want.x, want.y );
        while ((!moved || !clicked) && GetTickCount() - start < (external ? 700 : 300)) pump( 10 );
        printf( "   %3d,%-3d at=%s move=%s click=%s\n", points[i].x, points[i].y,
                name_of( found == top ? TOP : found == below ? BELOW : found == between && found ? BETWEEN : 0 ), name_of( moved ), name_of( clicked ) );
        if (!count && !i && (!moved || !clicked)) fail( "the first point came to no window" );
    }
    if (!between) print_order( " after the clicks" );
    fflush( stdout );
    count++;
}
#define CHECK( name, ... ) do { static const struct point points[] = { __VA_ARGS__ }; check( name, points, ARRAYSIZE(points) ); } while (0)
#define BOTH { W / 4, H / 2 }, { W * 3 / 4, H / 2 }

static HWND create( HWND owner, DWORD exstyle, int id )
{
    HWND hwnd = CreateWindowExW( exstyle | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"hit", L"", WS_POPUP, X, Y, W, H, owner, 0, 0, 0 );
    ok( hwnd != 0 );
    set_id( hwnd, id, control );
    return hwnd;
}

static void show( HWND hwnd )
{
    ShowWindow( hwnd, SW_SHOWNOACTIVATE );
    UpdateWindow( hwnd );
}

static void done(void)
{
    DestroyWindow( top );
    top = 0;
    pump( 100 );
}

/* 32 bits for each pixel: the alpha value comes from pixel(), the rest is green */
static void per_pixel( BYTE (*pixel)( int, int ), BYTE all )
{
    BITMAPINFO info = { .bmiHeader = { .biSize = sizeof(BITMAPINFOHEADER), .biWidth = W, .biHeight = -H, .biPlanes = 1, .biBitCount = 32 }};
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, all, AC_SRC_ALPHA };
    POINT pos = { X, Y }, src = { 0, 0 };
    SIZE size = { W, H };
    HDC hdc = CreateCompatibleDC( 0 );
    DWORD *bits;
    HBITMAP bitmap = CreateDIBSection( 0, &info, DIB_RGB_COLORS, (void **)&bits, 0, 0 );
    int i;

    for (i = 0; i < W * H; i++)
    {
        BYTE alpha = pixel( i % W, i / W );
        bits[i] = (DWORD)alpha << 24 | alpha << 8;
    }
    SelectObject( hdc, bitmap );
    ok( UpdateLayeredWindow( top, 0, &pos, &size, hdc, &src, 0, &blend, ULW_ALPHA ) );
    DeleteDC( hdc );
    DeleteObject( bitmap );
}

static BYTE right_0( int x, int y ) { (void)y; return x < W / 2 ? 255 : 0; }
static BYTE solid( int x, int y ) { (void)x; (void)y; return 255; }
static BYTE ring( int x, int y ) { int d = (x - W / 2) * (x - W / 2) + (y - H / 2) * (y - H / 2); return d < 45 * 45 && d > 25 * 25 ? 255 : 0; }
/* more than 2048 parts, and a big hole in the middle. The place around 20,20 is solid */
static BYTE dither( int x, int y )
{
    if (x > 50 && x < 110 && y > 20 && y < 80) return 0;
    if (abs( x - 20 ) < 6 && abs( y - 20 ) < 6) return 255;
    return (x + y) % 2 ? 255 : 0;
}

static void region_right( int right )
{
    ok( SetWindowRgn( top, right ? CreateRectRgn( 0, 0, right, 1000 ) : 0, TRUE ) );
}

static void shapes(void)
{
    top = create( below, 0, TOP ); region_right( W / 2 ); show( top );
    CHECK( "region", BOTH, { W / 2 - 2, H / 2 }, { W / 2 + 1, H / 2 } );
    ok( SetWindowPos( top, 0, 0, 0, W, H + 60, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE ) );
    CHECK( "region, in the part that was added", { W / 4, H + 30 }, { W * 3 / 4, H + 30 } );
    ok( SetWindowPos( top, 0, X + 80, Y + 40, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE ) );
    CHECK( "region, at the new place", { W / 4, H + 30 }, { W * 3 / 4, H + 30 }, BOTH );
    done();

    top = create( below, WS_EX_LAYERED, TOP ); per_pixel( right_0, 255 ); show( top );
    per_pixel( right_0, 255 );  /* the same again, see fail-shape.c */
    CHECK( "alpha 255 and 0", BOTH, { W / 2 - 2, H / 2 }, { W / 2 + 1, H / 2 } );
    per_pixel( ring, 255 );
    CHECK( "alpha, a ring", { W / 2 + 35, H / 2 }, { W / 2, H / 2 }, { 5, 5 }, { W / 2, H / 2 - 35 } );
    per_pixel( dither, 255 );
    CHECK( "alpha, dithered with a hole", { 20, 20 }, { W / 2, H / 2 } );
    per_pixel( solid, 0 );
    CHECK( "alpha 255, but 0 for the whole window", BOTH );
    per_pixel( solid, 1 );
    CHECK( "alpha 255, but 1 for the whole window", BOTH );
    done();

    top = create( below, WS_EX_LAYERED, TOP );
    ok( SetLayeredWindowAttributes( top, KEY, 0, LWA_COLORKEY ) ); show( top );
    CHECK( "color key", BOTH );
    ok( SetLayeredWindowAttributes( top, 0, 0, LWA_ALPHA ) );
    CHECK( "alpha 0 for the whole window", BOTH );
    ok( SetLayeredWindowAttributes( top, 0, 1, LWA_ALPHA ) );
    CHECK( "alpha 1 for the whole window", BOTH );
    ok( SetLayeredWindowAttributes( top, 0, 0, LWA_ALPHA ) ); pump( 100 );
    ok( SetWindowLongW( top, GWL_EXSTYLE, GetWindowLongW( top, GWL_EXSTYLE ) & ~WS_EX_LAYERED ) );
    ok( RedrawWindow( top, NULL, 0, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW | RDW_FRAME ) );
    CHECK( "alpha 0, then not layered any more", BOTH );
    done();
}

/* A window of another thread or process. It ends with the event. */
static DWORD WINAPI other_window( void *arg )
{
    char *owner = arg;
    HWND hwnd = CreateWindowExW( WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"hit", L"between", WS_POPUP, X, Y, W, H, owner ? (HWND)(ULONG_PTR)strtoul( owner, 0, 16 ) : below, 0, 0, 0 );
    MSG msg;

    if (!hwnd) return 1;
    SetPropW( hwnd, L"id", (HANDLE)BETWEEN );
    SetPropW( hwnd, L"control", control );
    ShowWindow( hwnd, SW_SHOWNOACTIVATE );
    UpdateWindow( hwnd );
    PostMessageW( control, WM_APP + 2, (WPARAM)hwnd, 0 );
    SetTimer( 0, 0, 60000, 0 );     /* it does not stay if nobody ends it */
    while (GetMessageW( &msg, 0, 0, 0 ) > 0)
    {
        if (msg.message == WM_APP + 3 || (msg.message == WM_TIMER && !msg.hwnd)) { DestroyWindow( hwnd ); break; }
        DispatchMessageW( &msg );
    }
    return 0;
}

static void wait_between(void)
{
    DWORD start = GetTickCount();

    while (!between && GetTickCount() - start < 10000) pump( 10 );
    ok( between != 0 );
    ok( SetWindowPos( top, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ) );
    ok( SetWindowPos( between, top, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ) );
    pump( 100 );
    ok( GetWindow( top, GW_HWNDNEXT ) == between );
}

static void end_between(void)
{
    if (helper)
    {
        PostMessageW( between, WM_APP + 3, 0, 0 );
        ok( !WaitForSingleObject( helper, 5000 ) );
        CloseHandle( helper );
        helper = 0;
    }
    else DestroyWindow( between );
    between = 0;
    pump( 100 );
}

static void order(void)
{
    char path[MAX_PATH], command[MAX_PATH + 60];
    STARTUPINFOA startup = { .cb = sizeof(startup) };
    PROCESS_INFORMATION info;

    top = create( below, 0, TOP ); region_right( W / 2 ); show( top );

    between = create( below, 0, BETWEEN );
    ok( SetWindowPos( between, top, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ) );
    ok( GetWindow( top, GW_HWNDNEXT ) == between );
    CHECK( "region, a hidden window between", BOTH );
    show( between );
    ok( GetWindow( top, GW_HWNDNEXT ) == between );
    CHECK( "region, a visible window between", BOTH );
    EnableWindow( between, FALSE );
    CHECK( "region, a disabled window between", BOTH );
    EnableWindow( between, TRUE );
    ok( SetWindowPos( between, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ) );
    CHECK( "the window between is now on top", BOTH );
    ok( SetWindowPos( between, top, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ) );
    CHECK( "and between again", BOTH );
    SetCapture( below );
    CHECK( "below has the capture", BOTH );
    ReleaseCapture();
    region_right( 0 );
    top_lets_through = TRUE;
    CHECK( "HTTRANSPARENT, a window of the same thread between", BOTH );
    top_lets_through = FALSE;
    region_right( W / 2 );
    end_between();

    ok( (helper = CreateThread( 0, 0, other_window, 0, 0, 0 )) != 0 );
    wait_between();
    CHECK( "region, a window of another thread between", BOTH );
    region_right( 0 );
    top_lets_through = TRUE;
    CHECK( "HTTRANSPARENT, a window of another thread between", BOTH );
    top_lets_through = FALSE;
    region_right( W / 2 );
    end_between();

    GetModuleFileNameA( 0, path, MAX_PATH );
    sprintf( command, "\"%s\" child %lx %lx", path, (ULONG)(ULONG_PTR)below, (ULONG)(ULONG_PTR)control );
    ok( CreateProcessA( 0, command, 0, 0, FALSE, 0, 0, 0, &startup, &info ) );
    CloseHandle( info.hThread );
    helper = info.hProcess;
    wait_between();
    CHECK( "region, a window of another process between", BOTH );
    end_between();
    done();
}

static void life(void)
{
    HWND second;

    top = create( below, 0, TOP ); region_right( W / 2 ); show( top );
    CHECK( "region", BOTH );
    ShowWindow( top, SW_HIDE ); pump( 150 ); ShowWindow( top, SW_SHOWNOACTIVATE );
    CHECK( "hidden and shown", BOTH );
    ShowWindow( top, SW_HIDE ); region_right( W ); region_right( W / 2 ); pump( 150 ); ShowWindow( top, SW_SHOWNOACTIVATE );
    CHECK( "region set again while hidden", BOTH );
    /* its surface has to go to another parent, and maybe gets another role */
    second = CreateWindowExW( WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"hit", L"", WS_POPUP, X - 20, Y - 20, W + 40, H + 40, below, 0, 0, 0 );
    ok( second != 0 );
    set_id( second, BELOW, control );
    show( second );
    SetWindowLongPtrW( top, GWLP_HWNDPARENT, (LONG_PTR)second );
    ok( SetWindowPos( top, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED ) );
    CHECK( "another owner", BOTH );
    ShowWindow( second, SW_HIDE );
    CHECK( "the owner is hidden", BOTH );
    ShowWindow( second, SW_SHOWNOACTIVATE );
    ok( SetWindowPos( top, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ) );
    CHECK( "and shown", BOTH );
    SetWindowLongPtrW( top, GWLP_HWNDPARENT, (LONG_PTR)below );
    DestroyWindow( second );
    /* on Wayland a window without an owner needs another kind of surface, and then again one */
    ShowWindow( top, SW_HIDE );
    SetWindowLongPtrW( top, GWLP_HWNDPARENT, 0 );
    SetWindowLongW( top, GWL_EXSTYLE, GetWindowLongW( top, GWL_EXSTYLE ) | WS_EX_APPWINDOW );
    ShowWindow( top, SW_SHOWNOACTIVATE );
    pump( 300 );
    ShowWindow( top, SW_HIDE );
    SetWindowLongPtrW( top, GWLP_HWNDPARENT, (LONG_PTR)below );
    SetWindowLongW( top, GWL_EXSTYLE, GetWindowLongW( top, GWL_EXSTYLE ) & ~WS_EX_APPWINDOW );
    ShowWindow( top, SW_SHOWNOACTIVATE );
    ok( SetWindowPos( top, HWND_TOP, X, Y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE ) );
    CHECK( "without an owner for a moment", BOTH );
    done();
}

int main( int argc, char **argv )
{
    WNDCLASSW cls = {0};
    const char *group;

    cls.lpfnWndProc = proc;
    cls.lpszClassName = L"hit";
    cls.hCursor = LoadCursorW( 0, (const WCHAR *)IDC_ARROW );
    RegisterClassW( &cls );
    if (argc > 3 && !strcmp( argv[1], "child" ))
    {
        control = (HWND)(ULONG_PTR)strtoul( argv[3], 0, 16 );
        return other_window( argv[2] );
    }
    external = argc > 1 && !strcmp( argv[1], "external" );
    group = argc > 1 + external ? argv[1 + external] : "";
    ok( (control = CreateWindowExW( 0, L"hit", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, 0, 0 )) != 0 );
    ok( (below = CreateWindowExW( 0, L"hit", L"below", WS_POPUP, 0, 0, 800, 600, 0, 0, 0, 0 )) != 0 );
    set_id( below, BELOW, control );
    ShowWindow( below, SW_SHOW );
    UpdateWindow( below );
    SetForegroundWindow( below );
    pump( 1000 );
    if (external)
    {
        POINT there = { GetSystemMetrics( SM_CXSCREEN ) / 2, GetSystemMetrics( SM_CYSCREEN ) / 2 };
        int i;

        for (i = 0; i < 3; i++)     /* more than once, a click can still move the window */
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
    if (!*group || !strcmp( group, "shapes" )) shapes();
    if (!*group || !strcmp( group, "order" )) order();
    if (!*group || !strcmp( group, "life" )) life();
    printf( "%d cases measured%s\n", count, invalid ? ", INVALID" : "" );
    return invalid ? 2 : 0;
}
