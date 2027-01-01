/* A program moves the mouse while a small window of its own appears. Where is the mouse afterwards? The case of test_rawinput() in Wine's
 * user32 input test, line 3221 of 11.23, without what runs before it. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   raw-move.exe [full] [ROUNDS]     full: a window that fills the screen is shown and closed first, as an earlier test there does
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o raw-move.exe raw-move.c -lgdi32 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        if (ms) Sleep( 2 );
    } while ((int)(end - GetTickCount()) > 0);
}

int main( int argc, char **argv )
{
    int full = argc > 1 && !strcmp( argv[1], "full" ), rounds = argc > 1 + full ? atoi( argv[1 + full] ) : 17, i, wrong = 0;
    POINT start, before, after;
    HWND hwnd;

    setvbuf( stdout, NULL, _IONBF, 0 );
    if (full)
    {
        hwnd = CreateWindowA( "static", "full", WS_VISIBLE | WS_POPUP, 0, 0, GetSystemMetrics( SM_CXSCREEN ), GetSystemMetrics( SM_CYSCREEN ), 0, 0, 0, 0 );
        pump( 500 );
        GetCursorPos( &start );
        printf( "with the full window the mouse is at %ld,%ld\n", start.x, start.y );
        DestroyWindow( hwnd );
        pump( 200 );
    }
    SetCursorPos( 100, 100 );
    pump( 0 );
    GetCursorPos( &start );
    printf( "start %ld,%ld\n", start.x, start.y );

    for (i = 0; i < rounds; i++)
    {
        GetCursorPos( &before );
        hwnd = CreateWindowA( "static", "small", WS_VISIBLE | WS_POPUP, before.x - 50, before.y - 50, 100, 100, 0, 0, 0, 0 );
        SetForegroundWindow( hwnd );
        UpdateWindow( hwnd );
        pump( 100 );
        mouse_event( MOUSEEVENTF_MOVE, 5, 0, 0, 0 );
        pump( 0 );
        GetCursorPos( &after );
        if (after.x - before.x != 5 && after.x - before.x != 4) wrong++;
        printf( "%d: %ld,%ld to %ld,%ld%s\n", i, before.x, before.y, after.x, after.y, after.x - before.x == 5 || after.x - before.x == 4 ? "" : "  WRONG" );
        DestroyWindow( hwnd );
        pump( 20 );
    }
    printf( "RESULT %d of %d wrong\n", wrong, rounds );
    return !!wrong;
}
