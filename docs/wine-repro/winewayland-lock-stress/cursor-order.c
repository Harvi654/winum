/* A program changes its cursor while the pointer comes into the window. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   cursor-order.exe [SECONDS]
 *
 * The driver sets the cursor from two threads then: the one that reads the events of the compositor gives the window its last cursor, and
 * the one of the window gives it the new cursor. The last cursor of the program has to stay. The two have different hotspots, so
 * they can be told apart in the log of WAYLAND_DEBUG=1. "CHECK 3" or "CHECK 9" in the same log says which one it is now.
 * cursor-order.py reads the log. The mouse is moved from outside, into the window and out of it. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HCURSOR create_cursor( int hotspot )
{
    BYTE and[32 * 4], xor[32 * 4];
    memset( and, 0, sizeof(and) );
    memset( xor, hotspot == 3 ? 0 : 0xff, sizeof(xor) );
    return CreateCursor( NULL, hotspot, hotspot, 32, 32, and, xor );
}

static DWORD entered;

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_SETCURSOR) return TRUE;   /* stays as it is */
    if (msg == WM_MOUSELEAVE) entered = 0;
    if (msg == WM_MOUSEMOVE && !entered)
    {
        TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent( &track );
        entered = GetTickCount() | 1;
    }
    return DefWindowProcA( hwnd, msg, wp, lp );
}

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;
    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 1 );
    }
}

int main( int argc, char **argv )
{
    WNDCLASSA wc = { 0, proc, 0, 0, GetModuleHandleA( NULL ), 0, 0, CreateSolidBrush( RGB( 0, 0, 200 ) ), 0, "cursor-order" };
    DWORD end = GetTickCount() + 1000 * (argc > 1 ? atoi( argv[1] ) : 15);
    HCURSOR cursors[2] = { create_cursor( 3 ), create_cursor( 9 ) };
    int i;

    RegisterClassA( &wc );
    CreateWindowA( "cursor-order", "cursor-order", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 500, 400, 0, 0, 0, 0 );
    pump( 1500 );
    for (i = 0; (int)(end - GetTickCount()) > 0; i++)
    {
        SetCursor( cursors[i % 2] );
        pump( 170 + i * 37 % 60 );
        if (!entered || GetTickCount() - entered < 150) continue;   /* may still be on its way */
        fprintf( stderr, "CHECK %d\n", i % 2 ? 9 : 3 );
        fflush( stderr );
    }
    return 0;
}
