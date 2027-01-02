/* MEASURE: a command that would restore a minimized window is refused. What does the window still know afterwards? For R184.
 *   minimized-refused.exe       safe on Windows, half a minute. It doesn't click and doesn't touch the mode of the screen
 * For each case a new window is shown, maximized or not, minimized, and gets one command. That one is allowed, or the window refuses
 * WM_QUERYOPEN, or a WH_CBT hook refuses HCBT_MINMAX. Then SW_RESTORE comes, after SW_MINIMIZE if the window isn't minimized any more,
 * and nothing is refused. Printed are
 *   the state      n normal, m maximized, i minimized, h in front of it if it is hidden
 *   flags, show    what GetWindowPlacement() says, flags 2 is WPF_RESTORETOMAXIMIZED, and the normal rectangle
 *   asked          how often WM_QUERYOPEN and the hook were asked by the command
 * SetWindowPlacement() also gets another normal rectangle, to see if that is taken. Nothing is judged here.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

enum { PLACE = 100, FLAGS = 200 };
static const struct { int cmd; const char *name; } commands[] =
{
    {SW_SHOWNORMAL, "SW_SHOWNORMAL"}, {SW_RESTORE, "SW_RESTORE"}, {SW_SHOWNOACTIVATE, "SW_SHOWNOACTIVATE"}, {SW_SHOWDEFAULT, "SW_SHOWDEFAULT"},
    {SW_MAXIMIZE, "SW_MAXIMIZE"},
    {PLACE + SW_SHOWNORMAL, "placement SW_SHOWNORMAL flags 0"}, {PLACE + FLAGS + SW_SHOWNORMAL, "placement SW_SHOWNORMAL flags 2"},
    {PLACE + SW_RESTORE, "placement SW_RESTORE flags 0"}, {PLACE + FLAGS + SW_RESTORE, "placement SW_RESTORE flags 2"},
    {PLACE + SW_SHOWNOACTIVATE, "placement SW_SHOWNOACTIVATE flags 0"}, {PLACE + FLAGS + SW_SHOWNOACTIVATE, "placement SW_SHOWNOACTIVATE flags 2"},
    {PLACE + SW_MAXIMIZE, "placement SW_MAXIMIZE flags 0"}, {PLACE + FLAGS + SW_MAXIMIZE, "placement SW_MAXIMIZE flags 2"},
    {PLACE + SW_SHOWMINIMIZED, "placement SW_SHOWMINIMIZED flags 0"}, {PLACE + FLAGS + SW_SHOWMINIMIZED, "placement SW_SHOWMINIMIZED flags 2"},
};
static enum { NOBODY, WINDOW, HOOK } refuses;
static const char *const names[] = {"allowed", "WM_QUERYOPEN refused", "HCBT_MINMAX refused"};
static int queries, hooks;
static HWND window;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (hwnd == window && msg == WM_QUERYOPEN)
    {
        queries++;
        if (refuses == WINDOW) return 0;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static LRESULT CALLBACK cbt( int code, WPARAM wp, LPARAM lp )
{
    if (code == HCBT_MINMAX && (HWND)wp == window)
    {
        hooks++;
        if (refuses == HOOK) return 1;
    }
    return CallNextHookEx( 0, code, wp, lp );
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

static const char *state( char *text )
{
    WINDOWPLACEMENT place = {sizeof(place)};
    GetWindowPlacement( window, &place );
    sprintf( text, "%s%s flags %u show %u at %ld,%ld %ldx%ld", IsWindowVisible( window ) ? "" : "h", IsIconic( window ) ? "i" : IsZoomed( window ) ? "m" : "n",
             place.flags, place.showCmd, place.rcNormalPosition.left, place.rcNormalPosition.top,
             place.rcNormalPosition.right - place.rcNormalPosition.left, place.rcNormalPosition.bottom - place.rcNormalPosition.top );
    return text;
}

static BOOL run( int cmd )
{
    WINDOWPLACEMENT place = {sizeof(place)};
    if (cmd < PLACE) return ShowWindow( window, cmd );
    GetWindowPlacement( window, &place );
    place.flags = cmd >= PLACE + FLAGS ? WPF_RESTORETOMAXIMIZED : 0;
    place.showCmd = (cmd - PLACE) % FLAGS;
    SetRect( &place.rcNormalPosition, 90, 100, 410, 340 );
    return SetWindowPlacement( window, &place );
}

int main(void)
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "minimized-refused", .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1)};
    unsigned int i, maximized, who, cases = 0;
    char text[3][100];
    HWND first;
    BOOL ret;

    RegisterClassA( &class );
    SetWindowsHookExA( WH_CBT, cbt, 0, GetCurrentThreadId() );
    /* The first ShowWindow() of a program may take its command from STARTUPINFO. */
    first = CreateWindowExA( 0, "minimized-refused", "first", WS_OVERLAPPEDWINDOW, 20, 20, 200, 100, 0, 0, 0, 0 );
    ShowWindow( first, SW_SHOW );
    wait( 300 );
    for (who = NOBODY; who <= HOOK; who++)
    for (maximized = 0; maximized < 2; maximized++)
    for (i = 0; i < ARRAYSIZE(commands); i++)
    {
        window = CreateWindowExA( 0, "minimized-refused", "window", WS_OVERLAPPEDWINDOW, 60, 60, 300, 200, 0, 0, 0, 0 );
        if (!window)
        {
            printf( "INVALID no window, error %lu\n", GetLastError() );
            return 1;
        }
        ShowWindow( window, maximized ? SW_MAXIMIZE : SW_SHOW );
        wait( 60 );
        ShowWindow( window, SW_MINIMIZE );
        wait( 60 );
        state( text[0] );
        queries = hooks = 0;
        refuses = who;
        ret = run( commands[i].cmd );
        wait( 60 );
        refuses = NOBODY;
        state( text[1] );
        printf( "CASE %s, %s, %s: %s -> %s, returned %d, asked %d %d", names[who], maximized ? "maximized" : "normal", commands[i].name,
                text[0], text[1], !!ret, queries, hooks );
        if (!IsIconic( window )) ShowWindow( window, SW_MINIMIZE );
        ShowWindow( window, SW_RESTORE );
        printf( ", then %s\n", state( text[2] ) );
        fflush( stdout );
        DestroyWindow( window );
        cases++;
    }
    printf( "DONE %u\n", cases );
    return 0;
}
