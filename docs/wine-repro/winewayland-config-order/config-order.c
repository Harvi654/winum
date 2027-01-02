/* Which config of the compositor counts? Only for Wine, in order-compositor, which is told by the title of the window what to answer.
 *   config-order.exe           all cases
 * Of the messages WM_SIZE is printed, + maximized, o normal, - minimized, and M or N if the driver changes WS_MAXIMIZE by itself.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

static HWND window;
static char sizes[100];
static int failed, cases;
static enum {ALLOW, REFUSE_FIRST, REFUSE, DIALOG} on_restore;
static int restores, depth, deepest, seen_width;
static const char *tell_then;

static void wait( int ms );
static void tell( const char *text );

/* a program that looks at its messages while it restores its window, because it asks something, or shows a dialog when it is back */
static LRESULT restore( HWND hwnd, WPARAM wp, LPARAM lp )
{
    LRESULT ret = 0;
    BOOL first = !restores++;
    RECT rect;

    if (++depth > deepest) deepest = depth;
    if (on_restore == DIALOG) ret = DefWindowProcA( hwnd, WM_SYSCOMMAND, wp, lp );
    if (first || on_restore == REFUSE)
    {
        if (restores <= 5) tell( tell_then );
        wait( 300 );
    }
    GetWindowRect( hwnd, &rect );
    if (first) seen_width = rect.right - rect.left;
    if (on_restore == REFUSE_FIRST && !first) ret = DefWindowProcA( hwnd, WM_SYSCOMMAND, wp, lp );
    depth--;
    return ret;
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SYSCOMMAND && hwnd == window && (wp & 0xfff0) == SC_RESTORE && on_restore) return restore( hwnd, wp, lp );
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

/* The config comes when the program doesn't look at its messages, so it waits in the driver. A title is only sent with the next wait(). */
static void let_wait( const char *text )
{
    tell( text );
    wait( 100 );
    Sleep( 400 );
}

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
    on_restore = ALLOW;
    restores = depth = deepest = seen_width = 0;
}

/* The state, the size and the messages are counted apart, so that a right state doesn't hide a wrong size. width 0 and messages NULL: not looked
 * at. What is known to be wrong is no failure, but it is counted and printed. */
static struct { const char *name; int all, wrong, known; } parts[] = {{"state"}, {"size"}, {"messages"}, {"calls"}};

static int part( int which, BOOL ok, BOOL known )
{
    parts[which].all++;
    if (!ok && known) parts[which].known++;
    else if (!ok) parts[which].wrong++;
    return ok || known;
}

static void check_known( const char *what, const char *state, int width, BOOL width_known, const char *messages, BOOL messages_known )
{
    const char *is;
    BOOL ok, size, text;
    RECT rect;

    wait( 600 );
    is = IsIconic( window ) ? "i" : IsZoomed( window ) ? "m" : "n";
    GetWindowRect( window, &rect );
    size = !width || rect.right - rect.left == width;
    text = !messages || !strcmp( sizes, messages );
    ok = part( 0, !strcmp( is, state ), FALSE );
    if (width) ok &= part( 1, size, width_known );
    if (messages) ok &= part( 2, text, messages_known );
    printf( "%s %s: state %s width %ld messages %s, wanted %s %d %s\n", !ok ? "FAIL" : size && text ? "PASS" : "KNOWN", what, is, rect.right - rect.left,
            sizes[0] ? sizes : "none", state, width, messages ? messages[0] ? messages : "none" : "any" );
    fflush( stdout );
    cases++;
    failed += !ok;
    sizes[0] = 0;
}

static void check( const char *what, const char *state, int width, const char *messages )
{
    check_known( what, state, width, FALSE, messages, FALSE );
}

static void count( const char *what, int is, int wanted )
{
    printf( "%s %s: %d, wanted %d\n", is == wanted ? "PASS" : "FAIL", what, is, wanted );
    fflush( stdout );
    cases++;
    failed += is != wanted;
    part( 3, is == wanted, FALSE );
}

int main(void)
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "config-order", .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1)};
    unsigned int i;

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
    check_known( "maximized and restored", "n", 500, FALSE, "+o", TRUE );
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
    check_known( "maximized and restored", "n", 500, TRUE, "+o", TRUE );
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
    let_wait( "!send f 1280 800 300" );
    ShowWindow( window, SW_MINIMIZE );
    check( "minimized", "i", 0, NULL );
    tell( "!send fa 1280 800" );
    check( "back, and the compositor has it in fullscreen", "n", 1280, NULL );
    DestroyWindow( window );

    open( "7 a config with activated waits when the window is minimized", WS_OVERLAPPEDWINDOW );
    let_wait( "!send a 0 0 300" );
    ShowWindow( window, SW_MINIMIZE );
    check( "it is from before that, so it stays minimized", "i", 0, "-" );
    DestroyWindow( window );

    open( "8 a maximized window is restored by the user and minimized by the program", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 400 );
    let_wait( "!send a 0 0 300" );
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

    /* The waiting config has the state from before the request. If it isn't known for an old one, the window is a normal one again for a moment. */
    open( "11 a config waits when the program asks for another state", WS_OVERLAPPEDWINDOW );
    tell( "!answer yes 300" );
    let_wait( "!send a 0 0 300" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "maximized once", "m", 1296, "+" );
    DestroyWindow( window );

    open( "12 the program refuses to be restored once, and meanwhile another config comes", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_restore = REFUSE_FIRST;
    tell_then = "!send ma 1280 800";
    tell( "!send a 0 0" );
    check( "restored the second time, and maximized", "m", 1296, NULL );
    count( "SC_RESTORE", restores, 2 );
    DestroyWindow( window );

    open( "13 the program refuses to be restored each time, and each time another config comes, five in all", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_restore = REFUSE;
    tell_then = "!send a 0 0";
    tell( "!send a 0 0" );
    wait( 2000 );
    check( "it stays minimized", "i", 0, NULL );
    count( "SC_RESTORE", restores, 6 );
    printf( "NOTE the deepest call was %d\n", deepest );
    on_restore = ALLOW;
    tell( "!send ma 1280 800" );
    check( "allowed in the end", "m", 1296, NULL );
    DestroyWindow( window );

    open( "14 the program shows a dialog when it is restored, and the user maximizes its window", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_restore = DIALOG;
    tell_then = "!send ma 1280 800";
    tell( "!send a 0 0" );
    check( "maximized", "m", 1296, NULL );
    count( "width while the dialog is there", seen_width, 1296 );
    DestroyWindow( window );

    printf( "checks=%d failed=%d\n", cases, failed );
    for (i = 0; i < ARRAYSIZE(parts); i++)
        printf( "%s_checks=%d wrong=%d known_deviations=%d\n", parts[i].name, parts[i].all, parts[i].wrong, parts[i].known );
    return failed;
}
