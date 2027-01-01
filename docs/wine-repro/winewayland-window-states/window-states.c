/* What state does a window have after each change of it?
 *   window-states.exe          safe on Windows, it prints what Windows says
 *   window-states.exe modes    only for Wine, it changes the mode of the screen too
 * With Wine window-states.py runs it, and adds what the driver asked for, and what the compositor answered.
 * After each step the program only handles messages for a while. Nothing is clicked.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later. */
#include <windows.h>
#include <stdio.h>

static HWND window;
static char sizes[64];
static int number;
static RECT monitor;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SIZE && hwnd == window && strlen( sizes ) < 40)
        strcat( sizes, wp == SIZE_MINIMIZED ? "-" : wp == SIZE_MAXIMIZED ? "+" : wp == SIZE_RESTORED ? "o" : "?" );
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void wait( int ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) { TranslateMessage( &msg ); DispatchMessageA( &msg ); }
        Sleep( 5 );
    }
}

static void begin( const char *name )
{
    sizes[0] = 0;
    fprintf( stderr, "\nSTEP %d %s\n", ++number, name );
    fflush( stderr );
}

/* the state that the program asked for: n normal, m maximized, i minimized, h hidden */
static void end( const char *wanted )
{
    WINDOWPLACEMENT place = {sizeof(place)};
    const char *is;
    RECT rect, client;

    wait( 700 );
    GetWindowRect( window, &rect );
    GetClientRect( window, &client );
    GetWindowPlacement( window, &place );
    is = !IsWindowVisible( window ) ? "h" : IsIconic( window ) ? "i" : IsZoomed( window ) ? "m" : "n";
    fprintf( stderr, "\nSTATE wanted %s is %s%s window %ld,%ld %ldx%ld client %ldx%ld normal %ldx%ld sizes %s\n", wanted, is,
             IsWindowVisible( window ) ? "" : IsIconic( window ) ? "i" : IsZoomed( window ) ? "m" : "n",
             rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, client.right, client.bottom,
             place.rcNormalPosition.right - place.rcNormalPosition.left, place.rcNormalPosition.bottom - place.rcNormalPosition.top,
             sizes[0] ? sizes : "none" );
    fflush( stderr );
}

static void show( const char *name, int cmd, const char *wanted ) { begin( name ); ShowWindow( window, cmd ); end( wanted ); }
static void place( const char *name, int x, int y, int w, int h, const char *wanted )
{
    begin( name );
    SetWindowPos( window, 0, x, y, w, h, SWP_NOZORDER );
    end( wanted );
}
static void create( DWORD style, int x, int y, int w, int h )
{
    HWND old = window;
    window = CreateWindowExA( 0, "window-states", "window-states", style, x, y, w, h, 0, 0, 0, 0 );
    if (old) DestroyWindow( old );
}
static void mode( const char *name, int width, int height, const char *wanted )
{
    DEVMODEA mode = {.dmSize = sizeof(mode), .dmFields = DM_PELSWIDTH | DM_PELSHEIGHT, .dmPelsWidth = width, .dmPelsHeight = height};
    begin( name );
    if (ChangeDisplaySettingsA( width ? &mode : NULL, width ? CDS_FULLSCREEN : 0 )) fprintf( stderr, "\nNOTE the mode can't be changed\n" );
    end( wanted );
}

static BOOL CALLBACK other_monitor( HMONITOR handle, HDC dc, RECT *rect, LPARAM lp )
{
    if (!rect->left && !rect->top) return TRUE;
    *(RECT *)lp = *rect;
    return FALSE;
}

int main( int argc, char **argv )
{
    WNDCLASSA class = {.lpfnWndProc = proc, .lpszClassName = "window-states", .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1)};
    MONITORINFO info = {sizeof(info)};
    RECT other = {0};
    int w, h;

    RegisterClassA( &class );
    GetMonitorInfoA( MonitorFromPoint( (POINT){0}, MONITOR_DEFAULTTOPRIMARY ), &info );
    monitor = info.rcMonitor; w = monitor.right; h = monitor.bottom;
    EnumDisplayMonitors( 0, NULL, other_monitor, (LPARAM)&other );
    fprintf( stderr, "\nSCREEN %dx%d work %ldx%ld monitors %d\n", w, h, info.rcWork.right - info.rcWork.left, info.rcWork.bottom - info.rcWork.top,
             GetSystemMetrics( SM_CMONITORS ) );

    create( WS_OVERLAPPEDWINDOW, 100, 80, 500, 400 );
    show( "normal: shown", SW_SHOW, "n" );
    place( "normal: sized", 150, 100, 600, 450, "n" );
    show( "normal: maximized", SW_MAXIMIZE, "m" );
    show( "maximized: restored", SW_RESTORE, "n" );
    show( "normal: minimized", SW_MINIMIZE, "i" );
    show( "minimized: restored", SW_RESTORE, "n" );
    show( "normal: maximized again", SW_MAXIMIZE, "m" );
    show( "maximized: minimized", SW_MINIMIZE, "i" );
    show( "minimized: restored to maximized", SW_RESTORE, "m" );
    show( "maximized: hidden", SW_HIDE, "h" );
    show( "hidden: shown, still maximized", SW_SHOW, "m" );
    show( "maximized: restored again", SW_RESTORE, "n" );
    show( "normal: hidden", SW_HIDE, "h" );
    show( "hidden: shown", SW_SHOW, "n" );
    begin( "normal: maximized and restored at once" );
    ShowWindow( window, SW_MAXIMIZE ); ShowWindow( window, SW_RESTORE );
    end( "n" );
    begin( "normal: restored and maximized at once" );
    ShowWindow( window, SW_MAXIMIZE ); ShowWindow( window, SW_RESTORE ); ShowWindow( window, SW_MAXIMIZE );
    end( "m" );

    create( WS_OVERLAPPEDWINDOW, 100, 80, 500, 400 );
    show( "new: first shown maximized", SW_SHOWMAXIMIZED, "m" );
    show( "new: restored", SW_RESTORE, "n" );

    create( WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX, 100, 80, 500, 400 );
    show( "fixed size: shown", SW_SHOW, "n" );
    show( "fixed size: maximized", SW_MAXIMIZE, "m" );
    show( "fixed size: restored", SW_RESTORE, "n" );

    create( WS_POPUP, 0, 0, w, h );
    show( "fullscreen: first shown", SW_SHOW, "n" );
    place( "fullscreen: made smaller", 100, 80, 500, 400, "n" );
    place( "popup: made fullscreen", 0, 0, w, h, "n" );
    show( "fullscreen: minimized", SW_MINIMIZE, "i" );
    show( "minimized: restored to fullscreen", SW_RESTORE, "n" );
    show( "fullscreen: hidden", SW_HIDE, "h" );
    show( "hidden: shown fullscreen", SW_SHOW, "n" );

    create( WS_OVERLAPPEDWINDOW, 100, 80, 500, 400 );
    show( "caption: shown", SW_SHOW, "n" );
    place( "caption: as large as the monitor", 0, 0, w, h, "n" );
    place( "caption: made smaller", 100, 80, 500, 400, "n" );

    if (other.right)
    {
        place( "normal: to the other monitor", other.left + 60, other.top + 60, 500, 400, "n" );
        show( "other monitor: maximized", SW_MAXIMIZE, "m" );
        show( "other monitor: restored", SW_RESTORE, "n" );
        place( "normal: back to the first monitor", 100, 80, 500, 400, "n" );
    }
    if (argc > 1 && !strcmp( argv[1], "modes" ))
    {
        mode( "mode: normal, a smaller one", 800, 600, "n" );
        show( "smaller mode: maximized", SW_MAXIMIZE, "m" );
        mode( "mode: maximized, back", 0, 0, "m" );
        create( WS_POPUP, 0, 0, w, h );
        show( "mode: fullscreen window", SW_SHOW, "n" );
        mode( "mode: fullscreen, a smaller one", 800, 600, "n" );
        place( "smaller mode: the window gets its size", 0, 0, 800, 600, "n" );
        mode( "mode: fullscreen, back", 0, 0, "n" );
    }
    fprintf( stderr, "\nDONE %d\n", number );
    return 0;
}
