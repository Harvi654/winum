/* last-move.exe [ROUNDS] [wheel]
 *
 * Moves the mouse twice, one point apart, and waits up to a second for the WM_MOUSEMOVE of the second place.
 * Nothing moves the mouse after that. A round is lost if the message never came although the cursor is there.
 * With wheel: turns the wheel twice by 120 instead, and waits until 240 have come. What another window gets is counted too: the
 * turns of a round that didn't come here are only lost if the window has the focus and the mouse is over it.
 * Ends after 40 seconds, and after 10 rounds that can't be judged. Until 2026-12-30 it counted calls of Sleep( 1 ), which are up to
 * 16 ms each on Windows, so a round without a message took up to 16 seconds.
 * Don't touch the mouse. The exit code is 1 if a round was lost, 3 if the measurement isn't valid.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/watchdog.h"

static HWND window;
static volatile LONG last = -1, count, turned;
static int rounds;
static BOOL wheel;
static int result = 3;
static POINT at;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_MOUSEMOVE)
    {
        InterlockedExchange( &last, (LONG)lp );
        InterlockedIncrement( &count );
    }
    if (msg == WM_MOUSEWHEEL)
    {
        InterlockedExchangeAdd( &turned, (short)HIWORD( wp ) );
        InterlockedIncrement( &count );
    }
    if (msg == WM_DESTROY) PostQuitMessage( 0 );
    return DefWindowProcA( hwnd, msg, wp, lp );
}

/* the mouse is where it was put, and nothing is in front */
static BOOL is_valid( POINT screen )
{
    GUITHREADINFO info = { sizeof(info) };
    POINT cursor;

    return GetCursorPos( &cursor ) && cursor.x == screen.x && cursor.y == screen.y && WindowFromPoint( cursor ) == window &&
           GetGUIThreadInfo( 0, &info ) && info.hwndActive == window;
}

static DWORD CALLBACK mover( void *arg )
{
    int i, lost = 0, elsewhere = 0;
    DWORD begin = GetTickCount(), start_wait;

    Sleep( 1000 );
    for (i = 0; i < rounds && elsewhere < 10 && GetTickCount() - begin < 40000; i++)
    {
        POINT client, screen;

        client.x = 20 + i % 300;
        client.y = 20 + (i * 7) % 200;
        screen = client;
        ClientToScreen( window, &screen );
        if (wheel)
        {
            /* the wheel goes to the window with the focus, or to the one below the mouse */
            if (!i) at = screen, SetCursorPos( screen.x, screen.y ), Sleep( 200 );
            turned = 0;
            mouse_event( MOUSEEVENTF_WHEEL, 0, 0, 120, 0 );
        }
        else SetCursorPos( screen.x + 1, screen.y );
        /* a different time in between in each round, 0 to 200 microseconds */
        {
            LARGE_INTEGER start, now, frequency;

            QueryPerformanceFrequency( &frequency );
            QueryPerformanceCounter( &start );
            do QueryPerformanceCounter( &now );
            while ((now.QuadPart - start.QuadPart) * 1000000 / frequency.QuadPart < i % 201);
        }
        if (wheel)
        {
            mouse_event( MOUSEEVENTF_WHEEL, 0, 0, 120, 0 );
            for (start_wait = GetTickCount(); GetTickCount() - start_wait < 1000 && turned < 240;) Sleep( 1 );
            if (turned > 240) elsewhere++;
            else if (turned < 240)
            {
                if (is_valid( at )) lost++;
                else elsewhere++;
            }
            continue;
        }
        SetCursorPos( screen.x, screen.y );
        for (start_wait = GetTickCount(); GetTickCount() - start_wait < 1000 && last != MAKELPARAM( client.x, client.y );) Sleep( 1 );
        if (last == MAKELPARAM( client.x, client.y )) continue;
        if (is_valid( screen )) lost++;
        else elsewhere++;
    }
    printf( "%s: %d rounds, %ld messages, lost %d, not judged %d\n", wheel ? "wheel" : "move", i, count, lost, elsewhere );
    if (!elsewhere && count) result = !!lost;
    else printf( "INVALID\n" );
    fflush( stdout );
    PostMessageA( window, WM_CLOSE, 0, 0 );
    return 0;
}

int main( int argc, char **argv )
{
    WNDCLASSA class = { 0, proc };
    MSG msg;

    start_watchdog( 55 );
    rounds = argc > 1 ? atoi( argv[1] ) : 2000;
    wheel = argc > 2 && !strcmp( argv[2], "wheel" );
    class.hInstance = GetModuleHandleA( NULL );
    class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
    class.hbrBackground = GetStockObject( WHITE_BRUSH );
    class.lpszClassName = "last-move";
    RegisterClassA( &class );
    window = CreateWindowExA( WS_EX_TOPMOST, "last-move", "last-move", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                              100, 100, 500, 400, 0, 0, class.hInstance, NULL );
    SetForegroundWindow( window );
    CloseHandle( CreateThread( NULL, 0, mover, NULL, 0, NULL ) );
    while (GetMessageA( &msg, NULL, 0, 0 ) > 0) DispatchMessageA( &msg );
    return result;
}
