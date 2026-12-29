/* last-move.exe [ROUNDS] [wheel]
 *
 * Moves the mouse twice, one point apart, and waits up to a second for the WM_MOUSEMOVE of the second place.
 * Nothing moves the mouse after that. A round is lost if the message never came although the cursor is there.
 * With wheel: turns the wheel twice by 120 instead, and waits until 240 have come.
 * Don't touch the mouse. The exit code is 1 if a round was lost, 3 if the measurement isn't valid.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HWND window;
static volatile LONG last = -1, count, turned;
static int rounds;
static BOOL wheel;
static int result = 3;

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

static DWORD CALLBACK mover( void *arg )
{
    int i, lost = 0, elsewhere = 0, waited;

    Sleep( 1000 );
    for (i = 0; i < rounds; i++)
    {
        POINT client, screen, cursor;

        client.x = 20 + i % 300;
        client.y = 20 + (i * 7) % 200;
        screen = client;
        ClientToScreen( window, &screen );
        if (wheel)
        {
            /* the wheel goes to the window with the focus, or to the one below the mouse */
            if (!i) SetCursorPos( screen.x, screen.y ), Sleep( 200 );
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
            for (waited = 0; waited < 1000 && turned < 240; waited++) Sleep( 1 );
            if (turned > 240) elsewhere++;
            else if (turned < 240) lost++;
            continue;
        }
        SetCursorPos( screen.x, screen.y );
        for (waited = 0; waited < 1000 && last != MAKELPARAM( client.x, client.y ); waited++) Sleep( 1 );
        if (last == MAKELPARAM( client.x, client.y )) continue;
        GetCursorPos( &cursor );
        if (cursor.x == screen.x && cursor.y == screen.y && WindowFromPoint( cursor ) == window) lost++;
        else elsewhere++;
    }
    printf( "%s: %d rounds, %ld messages, lost %d, not judged %d\n", wheel ? "wheel" : "move", rounds, count, lost, elsewhere );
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
