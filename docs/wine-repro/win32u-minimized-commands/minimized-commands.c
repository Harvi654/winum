/* MEASURE: what does each command make of a minimized window that was normal or maximized before?
 *   minimized-commands.exe       safe on Windows, 40 seconds. It doesn't click and doesn't touch the mode of the screen
 * For each case a new window is shown, maximized or not, minimized, perhaps hidden, and gets one command. Printed are
 *   the state      n normal, m maximized, i minimized, h in front of it if it is hidden
 *   flags, show    what GetWindowPlacement() says, flags 2 is WPF_RESTORETOMAXIMIZED
 *   messages       of that command, to the window, and the command that a WH_CBT hook got
 *   again          the state after another SW_MINIMIZE and SW_RESTORE: is it still known that the window was maximized?
 * Nothing is judged here. AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

enum { SYSTEM_RESTORE = 100, SYSTEM_MAXIMIZE, PLACE_NORMAL, PLACE_NORMAL_MAX, PLACE_RESTORE, PLACE_RESTORE_MAX, PLACE_SHOW_MAX };
static const struct { int cmd; const char *name; } commands[] =
{
    {SW_SHOWNORMAL, "SW_SHOWNORMAL"}, {SW_MAXIMIZE, "SW_MAXIMIZE"}, {SW_SHOWNOACTIVATE, "SW_SHOWNOACTIVATE"}, {SW_SHOW, "SW_SHOW"},
    {SW_SHOWNA, "SW_SHOWNA"}, {SW_RESTORE, "SW_RESTORE"}, {SW_SHOWDEFAULT, "SW_SHOWDEFAULT"}, {SYSTEM_RESTORE, "SC_RESTORE"},
    {SYSTEM_MAXIMIZE, "SC_MAXIMIZE"}, {PLACE_NORMAL, "placement SW_SHOWNORMAL flags 0"}, {PLACE_NORMAL_MAX, "placement SW_SHOWNORMAL flags 2"},
    {PLACE_RESTORE, "placement SW_RESTORE flags 0"}, {PLACE_RESTORE_MAX, "placement SW_RESTORE flags 2"}, {PLACE_SHOW_MAX, "placement SW_SHOW flags 2"},
};
static const struct { const char *name; DWORD style; BOOL child; } kinds[] =
{
    {"overlapped", WS_OVERLAPPEDWINDOW, FALSE}, {"popup", WS_POPUP, FALSE}, {"child", WS_CHILD | WS_OVERLAPPEDWINDOW, TRUE},
};
static char log_text[1000];
static HWND window;

static void note( const char *text ) { if (strlen( log_text ) + strlen( text ) + 2 < sizeof(log_text)) strcat( strcat( log_text, " " ), text ); }

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    char text[60] = "";
    if (hwnd == window) switch (msg)
    {
    case WM_SIZE: sprintf( text, "SIZE=%d", (int)wp ); break;
    case WM_QUERYOPEN: strcpy( text, "QUERYOPEN" ); break;
    case WM_GETMINMAXINFO: strcpy( text, "MINMAXINFO" ); break;
    case WM_SHOWWINDOW: sprintf( text, "SHOW=%d", (int)wp ); break;
    case WM_ACTIVATE: sprintf( text, "ACTIVATE=%d,%d", LOWORD( wp ), !!HIWORD( wp ) ); break;
    case WM_WINDOWPOSCHANGING: sprintf( text, "CHANGING=%x", ((WINDOWPOS *)lp)->flags ); break;
    case WM_WINDOWPOSCHANGED: sprintf( text, "CHANGED=%x", ((WINDOWPOS *)lp)->flags ); break;
    }
    if (text[0]) note( text );
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static LRESULT CALLBACK cbt( int code, WPARAM wp, LPARAM lp )
{
    char text[40];
    if (code == HCBT_MINMAX && (HWND)wp == window)
    {
        sprintf( text, "HOOK=%d", LOWORD( lp ) );
        note( text );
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

static const char *state(void)
{
    static char text[2][3];
    static int turn;
    char *s = text[turn ^= 1];
    sprintf( s, "%s%s", IsWindowVisible( window ) ? "" : "h", IsIconic( window ) ? "i" : IsZoomed( window ) ? "m" : "n" );
    return s;
}

static void placement( char *text )
{
    WINDOWPLACEMENT place = {sizeof(place)};
    GetWindowPlacement( window, &place );
    sprintf( text, "%s flags %u show %u", state(), place.flags, place.showCmd );
}

static void run( int cmd )
{
    WINDOWPLACEMENT place = {sizeof(place)};
    switch (cmd)
    {
    case SYSTEM_RESTORE: SendMessageA( window, WM_SYSCOMMAND, SC_RESTORE, 0 ); return;
    case SYSTEM_MAXIMIZE: SendMessageA( window, WM_SYSCOMMAND, SC_MAXIMIZE, 0 ); return;
    case PLACE_NORMAL: case PLACE_NORMAL_MAX: case PLACE_RESTORE: case PLACE_RESTORE_MAX: case PLACE_SHOW_MAX:
        GetWindowPlacement( window, &place );
        place.flags = cmd == PLACE_NORMAL || cmd == PLACE_RESTORE ? 0 : WPF_RESTORETOMAXIMIZED;
        place.showCmd = cmd == PLACE_SHOW_MAX ? SW_SHOW : cmd == PLACE_RESTORE || cmd == PLACE_RESTORE_MAX ? SW_RESTORE : SW_SHOWNORMAL;
        SetWindowPlacement( window, &place );
        return;
    }
    ShowWindow( window, cmd );
}

int main(void)
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "minimized-commands", .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1)};
    HWND parent;
    unsigned int kind, i, maximized, hidden, cases = 0;

    RegisterClassA( &class );
    SetWindowsHookExA( WH_CBT, cbt, 0, GetCurrentThreadId() );
    parent = CreateWindowExA( 0, "minimized-commands", "parent", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 20, 20, 700, 500, 0, 0, 0, 0 );
    /* The first ShowWindow() of a program may take its command from STARTUPINFO. */
    ShowWindow( parent, SW_SHOW );
    wait( 300 );
    for (kind = 0; kind < ARRAYSIZE(kinds); kind++)
    for (hidden = 0; hidden < 2; hidden++)
    for (maximized = 0; maximized < 2; maximized++)
    for (i = 0; i < ARRAYSIZE(commands); i++)
    {
        char before[60], after[60], messages[sizeof(log_text)];

        window = CreateWindowExA( 0, "minimized-commands", "window", kinds[kind].style, 60, 60, 300, 200, kinds[kind].child ? parent : 0, 0, 0, 0 );
        if (!window)
        {
            printf( "INVALID no window, error %lu\n", GetLastError() );
            return 1;
        }
        ShowWindow( window, maximized ? SW_MAXIMIZE : SW_SHOW );
        wait( 60 );
        ShowWindow( window, SW_MINIMIZE );
        if (hidden) ShowWindow( window, SW_HIDE );
        wait( 60 );
        placement( before );
        log_text[0] = 0;
        run( commands[i].cmd );
        wait( 60 );
        strcpy( messages, log_text );
        placement( after );
        ShowWindow( window, SW_MINIMIZE );
        ShowWindow( window, SW_RESTORE );
        printf( "CASE %s %s%s, %s: %s -> %s, again %s |%s\n", kinds[kind].name, hidden ? "hidden " : "", maximized ? "maximized" : "normal",
                commands[i].name, before, after, state(), messages );
        fflush( stdout );
        DestroyWindow( window );
        cases++;
    }
    printf( "DONE %u\n", cases );
    return 0;
}
