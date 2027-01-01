/* A small window whose owner is never shown lies over other windows of the program. Is it seen where the program put it, above them, and
 * does it get the click?
 *   popup-target.exe              Windows: looks at the screen and clicks by itself. Close other windows before
 *   popup-target.exe external     popup-target.py looks and clicks, for Wayland
 * Judged is what a user and the program can see, not which window is the parent inside Wine. Under Wayland the compositor places the main
 * windows, so a place is always measured from the main window below.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#define RED RGB(255,0,0)
#define GREEN RGB(0,255,0)
#define BLUE RGB(0,0,255)
#define PINK RGB(255,0,255)
#define YELLOW RGB(255,255,0)

static BOOL external;
static HWND a, b, hidden, hidden2;      /* two main windows and two owners that are never shown */
static HWND clicked;
static int number, bad, cases;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    switch (msg)
    {
    case WM_ERASEBKGND:
    {
        HBRUSH brush = CreateSolidBrush( (COLORREF)GetWindowLongPtrA( hwnd, GWLP_USERDATA ) );
        RECT rect;
        GetClientRect( hwnd, &rect );
        FillRect( (HDC)wp, &rect, brush );
        DeleteObject( brush );
        return 1;
    }
    case WM_MOUSEACTIVATE:
        if (GetWindowLongA( hwnd, GWL_EXSTYLE ) & WS_EX_NOACTIVATE) return MA_NOACTIVATE;
        break;
    case WM_LBUTTONDOWN: clicked = hwnd; return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void wait( int ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    }
}

/* the smallest rectangle with all points of a color on the screen, and how many of its points have it */
static BOOL find( COLORREF color, RECT *rect, int *share )
{
    int x, y, w, h, count = 0;

    memset( rect, 0, sizeof(*rect) ); *share = 0;
    if (external)
    {
        char line[100];
        printf( "FIND %d %d %d\n", GetRValue( color ), GetGValue( color ), GetBValue( color ) );
        fflush( stdout );
        if (!fgets( line, sizeof(line), stdin ) || sscanf( line, "%d %d %d %d %d", &x, &y, &w, &h, share ) != 5) ExitProcess( 2 );
        SetRect( rect, x, y, x + w, y + h );
        return w > 0;
    }
    else
    {
        int left = GetSystemMetrics( SM_XVIRTUALSCREEN ), top = GetSystemMetrics( SM_YVIRTUALSCREEN );
        int width = GetSystemMetrics( SM_CXVIRTUALSCREEN ), height = GetSystemMetrics( SM_CYVIRTUALSCREEN );
        BITMAPINFO info = {{sizeof(info.bmiHeader), width, -height, 1, 32}};
        DWORD *bits, want = GetRValue( color ) << 16 | GetGValue( color ) << 8 | GetBValue( color );
        HDC screen = GetDC( 0 ), dc = CreateCompatibleDC( screen );
        HBITMAP bitmap = CreateDIBSection( dc, &info, DIB_RGB_COLORS, (void **)&bits, 0, 0 );
        SelectObject( dc, bitmap );
        BitBlt( dc, 0, 0, width, height, screen, left, top, SRCCOPY | CAPTUREBLT );
        SetRect( rect, width, height, 0, 0 );
        for (y = 0; y < height; y++) for (x = 0; x < width; x++) if ((bits[y * width + x] & 0xffffff) == want)
        {
            count++;
            rect->left = min( rect->left, x ); rect->right = max( rect->right, x + 1 );
            rect->top = min( rect->top, y ); rect->bottom = max( rect->bottom, y + 1 );
        }
        if (count) *share = (int)(100.0 * count / (rect->right - rect->left) / (rect->bottom - rect->top));
        else memset( rect, 0, sizeof(*rect) );
        OffsetRect( rect, left, top );
        DeleteDC( dc ); DeleteObject( bitmap ); ReleaseDC( 0, screen );
        return count > 0;
    }
}

static void click( int x, int y )
{
    clicked = 0;
    if (external)
    {
        char line[100];
        printf( "CLICK %d %d\n", x, y );
        fflush( stdout );
        if (!fgets( line, sizeof(line), stdin )) ExitProcess( 2 );
    }
    else
    {
        INPUT input[2] = {{INPUT_MOUSE}, {INPUT_MOUSE}};
        input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN; input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
        SetCursorPos( x, y );
        wait( 50 );
        SendInput( 2, input, sizeof(*input) );
    }
    wait( 250 );
}

static HWND create( DWORD ex_style, DWORD style, int x, int y, int w, int h, HWND owner, COLORREF color )
{
    HWND hwnd = CreateWindowExA( ex_style, "popup-target", "", style, x, y, w, h, owner, 0, 0, 0 );
    SetWindowLongPtrA( hwnd, GWLP_USERDATA, color );
    return hwnd;
}
/* as WPF makes its menus and floating bars: no activation, no button in the taskbar, and an owner that nobody sees */
static HWND popup( int x, int y, HWND owner, COLORREF color )
{
    HWND hwnd = create( WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, WS_POPUP, x, y, 120, 80, owner, color );
    SetWindowPos( hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW );
    return hwnd;
}
static void judge( const char *name, BOOL good, const char *text )
{
    printf( "%s %d %s: %s\n", good ? "PASS" : "FAIL", ++number, name, text );
    fflush( stdout );
    cases++; bad += !good;
}

/* is this window seen whole, where it lies on that one, and does it get the click without being activated? */
static void look( const char *name, HWND hwnd, COLORREF color, HWND below, COLORREF below_color )
{
    HWND active = GetForegroundWindow();
    RECT seen, base, rect, client;
    POINT origin = {0};
    char text[300];
    int share, base_share, dx, dy;
    BOOL place, whole, click_good;

    wait( 500 );
    find( color, &seen, &share );
    find( below_color, &base, &base_share );
    GetWindowRect( hwnd, &rect );
    GetClientRect( below, &client );
    ClientToScreen( below, &origin );
    dx = (seen.left - base.left) - (rect.left - origin.x);
    dy = (seen.top - base.top) - (rect.top - origin.y);
    whole = seen.right - seen.left == 120 && seen.bottom - seen.top == 80 && share == 100;
    place = whole && base_share && abs( dx ) <= 1 && abs( dy ) <= 1;
    if (whole) click( (seen.left + seen.right) / 2, (seen.top + seen.bottom) / 2 );
    click_good = whole && clicked == hwnd && GetForegroundWindow() == active;
    /* under Wayland only the user and the compositor bring a main window to the front */
    sprintf( text, "%s%s, off by %d,%d, click %s%s", (base.right - base.left < client.right || base.bottom - base.top < client.bottom)
             ? "the main window below is covered itself, " : "", whole ? "whole" : share ? "a part is seen" : "not seen", whole ? dx : 0, whole ? dy : 0,
             !whole ? "not tried" : clicked == hwnd ? "right" : clicked ? "went to another window" : "went nowhere",
             GetForegroundWindow() == active ? "" : ", another window is active" );
    judge( name, place && click_good, text );
}
static void seen( const char *name, COLORREF color, BOOL wanted )
{
    RECT rect;
    int share;
    wait( 400 );
    find( color, &rect, &share );
    judge( name, !!share == wanted, share ? "seen" : "not seen" );
}
static void mains( int ax, int ay, int bx, int by )
{
    a = create( 0, WS_OVERLAPPEDWINDOW, ax, ay, 420, 320, 0, GREEN );
    ShowWindow( a, SW_SHOW );
    wait( 250 );
    b = 0;
    if (bx >= 0)
    {
        b = create( 0, WS_OVERLAPPEDWINDOW, bx, by, 420, 320, 0, BLUE );
        ShowWindow( b, SW_SHOW );
    }
    wait( 250 );
}
static void finish( void ) { if (a) DestroyWindow( a ); if (b) DestroyWindow( b ); a = b = 0; wait( 250 ); }

static BOOL CALLBACK other_monitor( HMONITOR handle, HDC dc, RECT *rect, LPARAM lp )
{
    if (!rect->left && !rect->top) return TRUE;
    *(RECT *)lp = *rect;
    return FALSE;
}

/* the window of another process: a yellow one, until it is ended */
static int other( int x, int y )
{
    HWND hwnd = create( WS_EX_NOACTIVATE, WS_POPUP, x, y, 200, 150, 0, YELLOW );
    SetWindowPos( hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW );
    wait( 20000 );
    return 0;
}

int main( int argc, char **argv )
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "popup-target", .hCursor = LoadCursorA( 0, (char *)IDC_ARROW )};
    PROCESS_INFORMATION pi;
    STARTUPINFOA si = {sizeof(si)};
    char cmd[MAX_PATH + 40];
    RECT second = {0}, rect;
    HWND p, q, glass;
    int share;

    RegisterClassA( &class );
    if (argc == 4) return other( atoi( argv[2] ), atoi( argv[3] ) );
    external = argc > 1 && !strcmp( argv[1], "external" );
    EnumDisplayMonitors( 0, NULL, other_monitor, (LPARAM)&second );
    hidden = create( 0, WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, 0, 0 );
    hidden2 = create( 0, WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, 0, 0 );

    mains( 40, 40, 500, 60 );
    p = popup( 640, 200, hidden, RED );
    look( "T1 two main windows, over the second", p, RED, b, BLUE );
    DestroyWindow( p );
    p = popup( 180, 180, hidden, RED );
    look( "T1 two main windows, over the first", p, RED, a, GREEN );
    DestroyWindow( p );
    finish();

    mains( 40, 40, 140, 100 );
    p = popup( 280, 220, hidden, RED );
    look( "T2 main windows that overlap, the second is in front", p, RED, b, BLUE );
    DestroyWindow( p );
    SetForegroundWindow( a );
    SetWindowPos( a, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE );
    wait( 300 );
    p = popup( 280, 220, hidden, RED );
    look( "T4 the same, the first was brought to the front", p, RED, a, GREEN );
    DestroyWindow( p );
    finish();

    mains( 100, 80, -1, 0 );
    p = popup( 240, 200, hidden, RED );
    look( "T3 the owner is never shown", p, RED, a, GREEN );
    SetWindowPos( p, 0, 300, 240, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE );
    look( "T3 moved by the program", p, RED, a, GREEN );

    q = popup( 340, 270, hidden2, PINK );
    look( "T7 a second one over the first", q, PINK, a, GREEN );
    DestroyWindow( p );
    look( "T7 the first is gone, the second stays", q, PINK, a, GREEN );
    DestroyWindow( q );

    p = popup( 240, 200, hidden2, RED );
    wait( 300 );
    DestroyWindow( hidden2 );
    judge( "T5 the owner is destroyed", !IsWindow( p ), IsWindow( p ) ? "the window is still there" : "the window went with it" );
    seen( "T5 and on the screen it is gone", RED, FALSE );
    hidden2 = create( 0, WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, 0, 0 );

    glass = create( WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, WS_POPUP, 120, 120, 360, 240, a, RGB(1,2,3) );
    SetLayeredWindowAttributes( glass, 0, 1, LWA_ALPHA );
    ShowWindow( glass, SW_SHOWNOACTIVATE );
    wait( 300 );
    p = popup( 240, 200, hidden, RED );
    wait( 300 );
    DestroyWindow( glass );
    look( "T6 opened over a transparent window, which is gone then", p, RED, a, GREEN );

    SetWindowLongPtrA( p, GWLP_HWNDPARENT, (LONG_PTR)a );
    look( "T10 the main window becomes its owner while it is shown", p, RED, a, GREEN );
    SetWindowLongPtrA( p, GWLP_HWNDPARENT, (LONG_PTR)hidden );
    look( "T10 and the hidden one again", p, RED, a, GREEN );
    SetWindowLongPtrA( p, GWLP_HWNDPARENT, (LONG_PTR)a );
    wait( 200 );
    DestroyWindow( a ); a = 0;
    judge( "T10 the new owner is destroyed", !IsWindow( p ), IsWindow( p ) ? "the window is still there" : "the window went with it" );
    seen( "T10 and on the screen it is gone", RED, FALSE );
    finish();

    /* Another window of this program is the active one, or the system activates a window of another program, and that may cover the popup. */
    mains( 100, 80, 620, 80 );
    p = popup( 240, 200, hidden, RED );
    wait( 300 );
    SetForegroundWindow( b );
    wait( 300 );
    DestroyWindow( a ); a = 0;
    judge( "T5 the window below is destroyed, that isn't its owner", IsWindow( p ) && IsWindowVisible( p ), IsWindowVisible( p ) ? "it is visible" : "it isn't" );
    seen( "T5 and on the screen it stays", RED, TRUE );
    if (!external)
    {
        char name[64] = "";
        GetClassNameA( WindowFromPoint( (POINT){260, 220} ), name, sizeof(name) );
        printf( "OBSERVED at the place of the popup is a window of the class %s\n", name );
    }
    DestroyWindow( p );
    finish();

    mains( 100, 80, -1, 0 );
    GetModuleFileNameA( 0, cmd + 1, MAX_PATH ); cmd[0] = '"';
    strcat( cmd, "\" other 200 170" );
    if (CreateProcessA( 0, cmd, 0, 0, FALSE, 0, 0, 0, &si, &pi ))
    {
        wait( 1500 );
        p = popup( 240, 200, hidden, RED );
        wait( 500 );
        find( YELLOW, &rect, &share );
        printf( "OBSERVED the window of the other process: %s\n", share ? "seen" : "not seen" );
        look( "T8 opened where a window of another process lies", p, RED, a, GREEN );
        TerminateProcess( pi.hProcess, 0 );
        DestroyWindow( p );
    }
    else judge( "T8 a window of another process", FALSE, "the process couldn't be started" );
    finish();

    if (second.right)
    {
        mains( 100, 80, -1, 0 );
        SetWindowPos( a, 0, second.left + 60, second.top + 50, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        wait( 400 );
        p = popup( second.left + 200, second.top + 180, hidden, RED );
        look( "T9 the main window was moved to the other monitor", p, RED, a, GREEN );
        DestroyWindow( p );
        finish();
    }
    else printf( "NOTE T9 needs a second monitor\n" );
    printf( "cases=%d failed=%d\n", cases, bad );
    fflush( stdout );
    return !!bad;
}
