/* Which config of the compositor counts? Only for Wine, in order-compositor, which is told by the title of the window what to answer.
 *   config-order.exe           all cases
 * Of the messages WM_SIZE is printed, + maximized, o normal, - minimized, and M or N if the driver changes WS_MAXIMIZE by itself.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

static HWND window;
static char sizes[100];
static int failed, cases;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_STYLECHANGED && hwnd == window && wp == (WPARAM)GWL_STYLE && strlen( sizes ) < 90)
    {
        STYLESTRUCT *style = (STYLESTRUCT *)lp;
        if ((style->styleOld ^ style->styleNew) & WS_MAXIMIZE) strcat( sizes, style->styleNew & WS_MAXIMIZE ? "M" : "N" );
    }
    if (msg == WM_SIZE && hwnd == window && strlen( sizes ) < 90)
        strcat( sizes, wp == SIZE_MINIMIZED ? "-" : wp == SIZE_MAXIMIZED ? "+" : "o" );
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

static void tell( const char *text ) { SetWindowTextA( window, text ); }

static void open( const char *name, DWORD style )
{
    printf( "CASE %s\n", name );
    fflush( stdout );
    window = CreateWindowExA( 0, "config-order", "config-order", style, 100, 80, 500, 400, 0, 0, 0, 0 );
    tell( "!answer yes 0" );
    tell( "!limits off" );
    ShowWindow( window, SW_SHOW );
    wait( 400 );
    sizes[0] = 0;
}

static void check( const char *what, const char *state, int width, const char *messages )
{
    const char *is;
    BOOL ok;
    RECT rect;

    wait( 600 );
    is = IsIconic( window ) ? "i" : IsZoomed( window ) ? "m" : "n";
    GetWindowRect( window, &rect );
    ok = !strcmp( is, state ) && (!width || rect.right - rect.left == width) && (!messages || !strcmp( sizes, messages ));
    printf( "%s %s: state %s width %ld messages %s, wanted %s %d %s\n", ok ? "PASS" : "FAIL", what, is, rect.right - rect.left, sizes[0] ? sizes : "none",
            state, width, messages ? messages[0] ? messages : "none" : "any" );
    fflush( stdout );
    cases++;
    failed += !ok;
    sizes[0] = 0;
}

int main(void)
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "config-order", .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1)};

    RegisterClassA( &class );

    open( "1 a request and its answer", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MAXIMIZE );
    check( "maximized", "m", 1296, NULL );
    tell( "!send a 0 0" );
    check( "the user takes it back in the compositor", "n", 0, NULL );
    DestroyWindow( window );

    open( "2 a request is refused", WS_OVERLAPPEDWINDOW );
    tell( "!answer no 0" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "refused at once", "n", 0, NULL );
    tell( "!answer no 200" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "refused later", "n", 0, NULL );
    DestroyWindow( window );

    open( "3 two requests before the first answer", WS_OVERLAPPEDWINDOW );
    tell( "!answer yes 150" );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 50 );
    ShowWindow( window, SW_RESTORE );
    check( "maximized and restored", "n", 500, NULL );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 400 );
    ShowWindow( window, SW_RESTORE );
    wait( 50 );
    ShowWindow( window, SW_MAXIMIZE );
    check( "restored and maximized", "m", 1296, NULL );
    DestroyWindow( window );

    /* When the first answer is sent, the second request has been seen already. So nothing tells that it is an old one. */
    open( "4 the same, with an answer that has the state of an old request", WS_OVERLAPPEDWINDOW );
    tell( "!answer old 150" );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 50 );
    ShowWindow( window, SW_RESTORE );
    check( "maximized and restored, the state is right in the end", "n", 0, NULL );
    DestroyWindow( window );

    open( "5 minimized, then the user wants it back", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    check( "minimized", "i", 0, "-" );
    tell( "!send - 0 0" );
    check( "a config without activated", "i", 0, "" );
    tell( "!send a 0 0" );
    check( "a config with activated", "n", 500, NULL );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    tell( "!send ma 1280 800" );
    check( "maximized in the compositor while it is minimized", "m", 1296, NULL );
    DestroyWindow( window );

    /* The config arrives while the window doesn't look at its messages, so it waits in the driver. No other one follows after the minimize. */
    open( "6 a config waits when the window is minimized", WS_OVERLAPPEDWINDOW );
    tell( "!send f 1280 800" );
    Sleep( 300 );
    ShowWindow( window, SW_MINIMIZE );
    check( "minimized", "i", 0, NULL );
    tell( "!send fa 1280 800" );
    check( "back, and the compositor has it in fullscreen", "n", 1280, NULL );
    DestroyWindow( window );

    open( "7 a config with activated waits when the window is minimized", WS_OVERLAPPEDWINDOW );
    tell( "!send a 0 0" );
    Sleep( 300 );
    ShowWindow( window, SW_MINIMIZE );
    check( "it is from before that, so it stays minimized", "i", 0, "-" );
    DestroyWindow( window );

    open( "8 a maximized window is restored by the user and minimized by the program", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 400 );
    tell( "!send a 0 0" );
    Sleep( 300 );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    tell( "!send a 0 0" );
    /* The program minimized a window that it took for a maximized one. */
    check( "back", "m", 1296, NULL );
    DestroyWindow( window );

    /* The limits are taken back with a commit of their own, and the compositor has a config for that too. */
    open( "9 a fixed size is maximized, and a config for the limits comes at once", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU );
    tell( "!limits 0" );
    tell( "!answer yes 200" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "maximized once", "m", 1286, "+" );
    DestroyWindow( window );

    open( "10 the same, but that config comes later, and still before the answer", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU );
    tell( "!limits 100" );
    tell( "!answer yes 300" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "maximized in the end", "m", 1286, NULL );
    DestroyWindow( window );

    printf( "checks=%d failed=%d\n", cases, failed );
    return failed;
}
