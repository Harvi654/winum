/* Which config of the compositor counts? Only for Wine, in order-compositor, which is told by the title of the window what to answer.
 *   config-order.exe           all cases
 *   config-order.exe 1|2       the first 14, or the others. Both can run at the same time, each in its own compositor and prefix
 *   config-order.exe refuse    those where a message can't be posted, with refuse-post.c
 * Of the messages WM_SIZE is printed, + maximized, o normal, - minimized, and M or N if the driver changes WS_MAXIMIZE by itself.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

static HWND window;
static char sizes[100];
static int failed, cases;
static enum {ALLOW, REFUSE_FIRST, REFUSE, DIALOG, DIALOG_FIRST, HIDE_SHOW} on_restore;
static enum {AT_ONCE, LATER, LATER_NO, LATER_NO_ONCE, HIDE_ONCE} on_query;
static int all_restores, restores, depth, deepest, seen_width;
static const char *tell_then;

static void wait( int ms );
static void tell( const char *text );

/* a program that looks at its messages while it restores its window, because it asks something, or shows a dialog when it is back */
/* For the compositor the window is a new one after that, while the program still answers for the old one (R203). */
static void hide_and_show( int how )
{
    ShowWindow( window, SW_HIDE );
    tell( "hidden" );
    wait( 200 );
    ShowWindow( window, how );
    wait( 200 );
    tell( tell_then );
    wait( 500 );
}

static LRESULT restore( HWND hwnd, WPARAM wp, LPARAM lp )
{
    LRESULT ret = 0;
    BOOL first = !restores++;
    RECT rect;

    if (++depth > deepest) deepest = depth;
    if (on_restore == DIALOG) ret = DefWindowProcA( hwnd, WM_SYSCOMMAND, wp, lp );
    if (on_restore == HIDE_SHOW) hide_and_show( SW_SHOWNORMAL );
    else if (first || on_restore == REFUSE)
    {
        if (restores <= 5 && tell_then) tell( tell_then );
        wait( 300 );
    }
    GetWindowRect( hwnd, &rect );
    if (first) seen_width = rect.right - rect.left;
    if (on_restore == DIALOG_FIRST || (on_restore == REFUSE_FIRST && !first)) ret = DefWindowProcA( hwnd, WM_SYSCOMMAND, wp, lp );
    depth--;
    return ret;
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SYSCOMMAND && hwnd == window && (wp & 0xfff0) == SC_RESTORE)
    {
        all_restores++;
        if (on_restore) return restore( hwnd, wp, lp );
    }
    if (msg == WM_QUERYOPEN && hwnd == window && on_query)
    {
        BOOL ret = on_query == LATER;
        if (on_query == HIDE_ONCE)
        {
            on_query = AT_ONCE;
            hide_and_show( SW_SHOWMINNOACTIVE );
            return TRUE;
        }
        if (on_query == LATER_NO_ONCE)
        {
            on_query = AT_ONCE;
            tell( tell_then );
        }
        wait( 300 );
        return ret;
    }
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
    on_query = AT_ONCE;
    all_restores = restores = depth = deepest = seen_width = 0;
}

/* The state, the size and the messages are counted apart, so that a right state doesn't hide a wrong size. width 0 and messages NULL: not looked
 * at. What is known to be wrong is no failure, but it is counted and printed. Only exactly what was seen before is known, anything else fails. */
static struct { const char *name; int all, wrong, known; } parts[] = {{"state"}, {"size"}, {"messages"}, {"calls"}};

static int part( int which, BOOL ok, BOOL known )
{
    parts[which].all++;
    if (!ok && known) parts[which].known++;
    else if (!ok) parts[which].wrong++;
    return ok || known;
}

static void check_known( const char *what, const char *state, int width, int height, const char *messages,
                         int known_width, int known_height, const char *known_messages )
{
    const char *is;
    BOOL ok, size, text, rect_ok;
    RECT rect = {0};
    int cx, cy;

    wait( 600 );
    is = IsIconic( window ) ? "i" : IsZoomed( window ) ? "m" : "n";
    rect_ok = GetWindowRect( window, &rect );
    cx = rect.right - rect.left;
    cy = rect.bottom - rect.top;
    size = rect_ok && (!width || (cx == width && cy == height));
    text = !messages || !strcmp( sizes, messages );
    ok = part( 0, !strcmp( is, state ), FALSE );
    if (width) ok &= part( 1, size, rect_ok && known_width && cx == known_width && cy == known_height );
    if (messages) ok &= part( 2, text, known_messages && !strcmp( sizes, known_messages ) );
    ok &= rect_ok;
    printf( "%s %s: state %s size %dx%d messages %s, wanted %s %dx%d %s\n", !ok ? "FAIL" : size && text ? "PASS" : "KNOWN", what, is, cx, cy,
            sizes[0] ? sizes : "none", state, width, height, messages ? messages[0] ? messages : "none" : "any" );
    fflush( stdout );
    cases++;
    failed += !ok;
    sizes[0] = 0;
}

static void check( const char *what, const char *state, int width, int height, const char *messages )
{
    check_known( what, state, width, height, messages, 0, 0, NULL );
}

static void count( const char *what, int is, int wanted )
{
    printf( "%s %s: %d, wanted %d\n", is == wanted ? "PASS" : "FAIL", what, is, wanted );
    fflush( stdout );
    cases++;
    failed += is != wanted;
    part( 3, is == wanted, FALSE );
}

static int summary(void)
{
    unsigned int i;

    printf( "checks=%d failed=%d\n", cases, failed );
    for (i = 0; i < ARRAYSIZE(parts); i++)
        printf( "%s_checks=%d wrong=%d known_deviations=%d\n", parts[i].name, parts[i].all, parts[i].wrong, parts[i].known );
    return failed;
}

/* refuse-post.c looks for this file, and deletes it when it has refused the message */
static void refuse( int which, int ms )
{
    char path[MAX_PATH] = "Z:";
    FILE *file;

    if (!GetEnvironmentVariableA( "REFUSE_POST_FILE", path + 2, sizeof(path) - 2 ) || !(file = fopen( path, "w" ))) exit( 99 );
    fprintf( file, "%d %d", which, ms );
    fclose( file );
}

static BOOL refused(void)
{
    char path[MAX_PATH] = "Z:";

    GetEnvironmentVariableA( "REFUSE_POST_FILE", path + 2, sizeof(path) - 2 );
    return GetFileAttributesA( path ) == INVALID_FILE_ATTRIBUTES;
}

/* R190: the message for a config can't be posted, once, and then another config comes */
static int refused_posts(void)
{
    open( "30 a normal window", WS_OVERLAPPEDWINDOW );
    refuse( 1, 0 );
    tell( "!send ma 1280 800" );
    wait( 600 );
    count( "messages refused", refused(), 1 );
    tell( "!send ma 1180 700" );
    check( "the next config counts", "m", 1196, 716, NULL );
    DestroyWindow( window );

    open( "31 a minimized window, and the message that waits for its restore", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    refuse( 2, 0 );
    tell( "!send ma 1280 800" );
    wait( 600 );
    count( "messages refused", refused(), 1 );
    tell( "!send ma 1180 700" );
    check( "the next config counts", "m", 1196, 716, NULL );
    DestroyWindow( window );

    /* As 16: the program refuses, and the message after that can't be posted. While that fails the next config comes, and no other one (R196). */
    open( "32 another config comes while the message for the first one fails", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_query = LATER_NO_ONCE;
    tell_then = "!send ma 1180 700 600";
    refuse( 3, 800 );
    tell( "!send ma 1280 800" );
    wait( 1500 );
    count( "messages refused", refused(), 1 );
    check( "the second config counts", "m", 1196, 716, NULL );
    DestroyWindow( window );
    return summary();
}

static void first_part(void)
{
    open( "1 a request and its answer", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MAXIMIZE );
    check( "maximized", "m", 1296, 816, NULL );
    tell( "!send a 0 0" );
    check( "the user takes it back in the compositor", "n", 0, 0, NULL );
    DestroyWindow( window );

    open( "2 a request is refused", WS_OVERLAPPEDWINDOW );
    tell( "!answer no 0" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "refused at once", "n", 0, 0, NULL );
    tell( "!answer no 200" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "refused later", "n", 0, 0, NULL );
    DestroyWindow( window );

    open( "3 two requests before the first answer", WS_OVERLAPPEDWINDOW );
    tell( "!answer yes 150" );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 50 );
    ShowWindow( window, SW_RESTORE );
    check_known( "maximized and restored", "n", 500, 400, "+o", 0, 0, NULL );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 400 );
    ShowWindow( window, SW_RESTORE );
    wait( 50 );
    ShowWindow( window, SW_MAXIMIZE );
    check( "restored and maximized", "m", 1296, 816, NULL );
    DestroyWindow( window );

    /* When the first answer is sent, the second request has been seen already. So nothing tells that it is an old one. */
    open( "4 the same, with an answer that has the state of an old request", WS_OVERLAPPEDWINDOW );
    tell( "!answer old 150" );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 50 );
    ShowWindow( window, SW_RESTORE );
    check_known( "maximized and restored", "n", 500, 400, "+o", 1296, 816, "+oM+N" );
    DestroyWindow( window );

    open( "5 minimized, then the user wants it back", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    check( "minimized", "i", 0, 0, "-" );
    tell( "!send - 0 0" );
    check( "a config without activated", "i", 0, 0, "" );
    tell( "!send a 0 0" );
    check( "a config with activated", "n", 500, 400, NULL );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    tell( "!send ma 1280 800" );
    check( "maximized in the compositor while it is minimized", "m", 1296, 816, NULL );
    DestroyWindow( window );

    /* The config arrives while the window doesn't look at its messages, so it waits in the driver. No other one follows after the minimize. */
    open( "6 a config waits when the window is minimized", WS_OVERLAPPEDWINDOW );
    let_wait( "!send f 1280 800 300" );
    ShowWindow( window, SW_MINIMIZE );
    check( "minimized", "i", 0, 0, NULL );
    tell( "!send fa 1280 800" );
    check( "back, and the compositor has it in fullscreen", "n", 1280, 800, NULL );
    DestroyWindow( window );

    open( "7 a config with activated waits when the window is minimized", WS_OVERLAPPEDWINDOW );
    let_wait( "!send a 0 0 300" );
    ShowWindow( window, SW_MINIMIZE );
    check( "it is from before that, so it stays minimized", "i", 0, 0, "-" );
    DestroyWindow( window );

    open( "8 a maximized window is restored by the user and minimized by the program", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MAXIMIZE );
    wait( 400 );
    let_wait( "!send a 0 0 300" );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    tell( "!send a 0 0" );
    /* The program minimized a window that it took for a maximized one. */
    check( "back", "m", 1296, 816, NULL );
    DestroyWindow( window );

    /* The limits are taken back with a commit of their own, and the compositor has a config for that too. */
    open( "9 a fixed size is maximized, and a config for the limits comes at once", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU );
    tell( "!limits 0" );
    tell( "!answer yes 200" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "maximized once", "m", 1286, 806, "+" );
    DestroyWindow( window );

    open( "10 the same, but that config comes later, and still before the answer", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU );
    tell( "!limits 100" );
    tell( "!answer yes 300" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "maximized in the end", "m", 1286, 806, NULL );
    DestroyWindow( window );

    /* The waiting config has the state from before the request. If it isn't known for an old one, the window is a normal one again for a moment. */
    open( "11 a config waits when the program asks for another state", WS_OVERLAPPEDWINDOW );
    tell( "!answer yes 300" );
    let_wait( "!send a 0 0 300" );
    ShowWindow( window, SW_MAXIMIZE );
    check( "maximized once", "m", 1296, 816, "+" );
    DestroyWindow( window );

    open( "12 the program refuses to be restored once, and meanwhile another config comes", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_restore = REFUSE_FIRST;
    tell_then = "!send ma 1280 800";
    tell( "!send a 0 0" );
    check( "restored the second time, and maximized", "m", 1296, 816, NULL );
    count( "SC_RESTORE", restores, 2 );
    DestroyWindow( window );

    open( "13 the program refuses to be restored each time, and each time another config comes, five in all", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_restore = REFUSE;
    tell_then = "!send a 0 0";
    tell( "!send a 0 0" );
    wait( 2000 );
    check( "it stays minimized", "i", 0, 0, NULL );
    count( "SC_RESTORE", restores, 6 );
    printf( "NOTE the deepest call was %d\n", deepest );
    on_restore = ALLOW;
    tell( "!send ma 1280 800" );
    check( "allowed in the end", "m", 1296, 816, NULL );
    DestroyWindow( window );

    open( "14 the program shows a dialog when it is restored, and the user maximizes its window", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_restore = DIALOG;
    tell_then = "!send ma 1280 800";
    tell( "!send a 0 0" );
    check( "maximized", "m", 1296, 816, NULL );
    count( "width while the dialog is there", seen_width, 1296 );
    DestroyWindow( window );
}

static void second_part(void)
{
    /* The message for the config is there before the window is restored, so these look at it while it is still minimized (R189). No other
     * config follows. */
    open( "15 the program looks at its messages in WM_QUERYOPEN, and allows it", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_query = LATER;
    tell( "!send ma 1280 800" );
    wait( 600 );
    check( "maximized", "m", 1296, 816, NULL );
    count( "SC_RESTORE", all_restores, 1 );
    DestroyWindow( window );

    open( "16 the same, and it refuses", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_query = LATER_NO;
    tell( "!send ma 1280 800" );
    wait( 600 );
    check( "it stays minimized", "i", 0, 0, NULL );
    count( "SC_RESTORE", all_restores, 1 );
    on_query = AT_ONCE;
    tell( "!send ma 1280 800" );
    check( "allowed later", "m", 1296, 816, NULL );
    DestroyWindow( window );

    open( "17 the program shows a dialog before it lets its window be restored", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_restore = DIALOG_FIRST;
    tell_then = NULL;
    tell( "!send ma 1280 800" );
    wait( 600 );
    check( "maximized", "m", 1296, 816, NULL );
    count( "SC_RESTORE", all_restores, 1 );
    DestroyWindow( window );

    open( "18 messages before it is allowed, and then a dialog", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_query = LATER;
    on_restore = DIALOG;
    tell_then = NULL;
    tell( "!send ma 1280 800" );
    wait( 900 );
    check( "maximized", "m", 1296, 816, NULL );
    count( "width while the dialog is there", seen_width, 1296 );
    DestroyWindow( window );

    /* as with the menu of a taskbar */
    open( "19 maximized in the compositor while it is minimized, and only then the user wants it back", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    tell( "!send m 1280 800" );
    check( "it stays minimized", "i", 0, 0, NULL );
    tell( "!send ma 1280 800" );
    check( "back and maximized", "m", 1296, 816, NULL );
    DestroyWindow( window );

    /* Nobody has changed anything in the compositor, so the program decides. Windows gives a normal window then. */
    open( "20 the program forgets while the window is minimized that it was maximized", WS_OVERLAPPEDWINDOW );
    {
        WINDOWPLACEMENT place = {sizeof(place)};
        ShowWindow( window, SW_MAXIMIZE );
        wait( 400 );
        ShowWindow( window, SW_MINIMIZE );
        wait( 400 );
        GetWindowPlacement( window, &place );
        place.flags = 0;
        place.showCmd = SW_SHOWMINIMIZED;
        SetWindowPlacement( window, &place );
        wait( 400 );
        tell( "!send ma 1280 800" );
        check( "back and normal", "n", 500, 400, NULL );
    }
    DestroyWindow( window );

    /* The message for a config is still to come when the window is hidden, and the compositor forgets a hidden window (R194). */
    open( "21 a config waits when the window is hidden, and it is shown later", WS_OVERLAPPEDWINDOW );
    let_wait( "!send m 1280 800 300" );
    ShowWindow( window, SW_HIDE );
    tell( "hidden" );
    wait( 300 );
    ShowWindow( window, SW_SHOW );
    check( "shown again", "n", 500, 400, NULL );
    tell( "!send ma 1280 800" );
    check( "maximized", "m", 1296, 816, NULL );
    tell( "!send ma 1180 700" );
    check( "another size", "m", 1196, 716, NULL );
    DestroyWindow( window );

    open( "22 the same, and it is shown before it looks at its messages", WS_OVERLAPPEDWINDOW );
    let_wait( "!send m 1280 800 300" );
    ShowWindow( window, SW_HIDE );
    tell( "hidden" );
    ShowWindow( window, SW_SHOW );
    check( "shown again", "n", 500, 400, NULL );
    tell( "!send ma 1280 800" );
    check( "maximized", "m", 1296, 816, NULL );
    tell( "!send ma 1180 700" );
    check( "another size", "m", 1196, 716, NULL );
    DestroyWindow( window );

    /* For the compositor it is a new window then, and that one was never maximized before it was minimized. */
    open( "23 a minimized window that was maximized is hidden and shown, forgets that, and the compositor maximizes it", WS_OVERLAPPEDWINDOW );
    {
        WINDOWPLACEMENT place = {sizeof(place)};
        ShowWindow( window, SW_MAXIMIZE );
        wait( 400 );
        ShowWindow( window, SW_MINIMIZE );
        wait( 400 );
        ShowWindow( window, SW_HIDE );
        tell( "hidden" );
        wait( 200 );
        ShowWindow( window, SW_SHOWMINNOACTIVE );
        wait( 400 );
        GetWindowPlacement( window, &place );
        place.flags = 0;
        place.showCmd = SW_SHOWMINNOACTIVE;
        SetWindowPlacement( window, &place );
        wait( 400 );
        tell( "!send m 1280 800" );
        check( "it stays minimized", "i", 0, 0, NULL );
        tell( "!send ma 1280 800" );
        check( "back and maximized", "m", 1296, 816, NULL );
    }
    DestroyWindow( window );

    open( "24 the program hides its window in WM_QUERYOPEN, shows it minimized, and allows it", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_query = HIDE_ONCE;
    tell_then = "!send ma 1280 800";
    tell( "!send a 0 0" );
    wait( 1200 );
    check( "the config for the new one counts", "m", 1296, 816, NULL );
    tell( "!send ma 1180 700" );
    check( "another size", "m", 1196, 716, NULL );
    DestroyWindow( window );

    open( "25 it hides and shows its window in SC_RESTORE, and the user maximizes the new one meanwhile", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_restore = HIDE_SHOW;
    tell_then = "!send ma 1280 800";
    tell( "!send a 0 0" );
    wait( 1200 );
    count( "width before it returns", seen_width, 1296 );
    check( "maximized", "m", 1296, 816, NULL );
    tell( "!send ma 1180 700" );
    check( "another size", "m", 1196, 716, NULL );
    DestroyWindow( window );

    /* Refused, so the window is minimized again, and for the driver the second click is from before that. Everybody agrees that it is minimized,
     * but the click is lost. Not looked at on Windows, so it is only printed. */
    open( "26 the user wants it back a second time while the program refuses in WM_QUERYOPEN", WS_OVERLAPPEDWINDOW );
    ShowWindow( window, SW_MINIMIZE );
    wait( 400 );
    on_query = LATER_NO_ONCE;
    tell_then = "!send ma 1280 800";
    tell( "!send a 0 0" );
    wait( 1500 );
    printf( "NOTE the second click %s\n", IsIconic( window ) ? "is lost" : "counts" );
    tell( "!send ma 1180 700" );
    check( "the next one counts", "m", 1196, 716, NULL );
    DestroyWindow( window );
}

int main( int argc, char **argv )
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "config-order", .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1)};

    RegisterClassA( &class );
    if (argc > 1 && !strcmp( argv[1], "refuse" )) return refused_posts();
    if (argc < 2 || atoi( argv[1] ) == 1) first_part();
    if (argc < 2 || atoi( argv[1] ) == 2) second_part();
    return summary();
}
