/* Windows that own each other in a long row: is the toplevel at its end still found?
 *
 * owner-depth.exe parent|below COUNT...
 *
 * parent: a dialog, COUNT owners that were never shown, and a window that is shown. The compositor has to hear that the dialog
 *         belongs to that window.
 * below:  COUNT popups, each one owned by the one before, on a window. A last popup, whose owner was never shown, is placed at the last
 *         of them. It has to lie on the window as well, and not be a window of its own.
 *
 * What the driver asked the compositor for is read from WAYLAND_DEBUG=1 by owner-depth.py.
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o owner-depth.exe owner-depth.c -lgdi32
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        MsgWaitForMultipleObjects( 0, NULL, FALSE, 10, QS_ALLINPUT );
    } while ((int)(end - GetTickCount()) > 0);
}

static HWND create( const char *title, DWORD style, int x, int y, int cx, int cy, HWND owner )
{
    HWND hwnd = CreateWindowExA( 0, "owner-depth", title, style, x, y, cx, cy, owner, 0, 0, 0 );
    if (!hwnd) { printf( "CreateWindowEx failed, %lu\n", GetLastError() ); exit( 2 ); }
    return hwnd;
}

int main( int argc, char **argv )
{
    WNDCLASSA class = {0};
    int i, j, count, below;

    setvbuf( stdout, NULL, _IONBF, 0 );
    setvbuf( stderr, NULL, _IONBF, 0 );
    if (argc < 3) return 2;
    below = !strcmp( argv[1], "below" );

    class.lpfnWndProc = DefWindowProcA;
    class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    class.lpszClassName = "owner-depth";
    RegisterClassA( &class );

    for (i = 2; i < argc; i++)
    {
        HWND window, owner, hidden, last;
        char title[32];

        count = atoi( argv[i] );
        fprintf( stderr, "### %s %d\n", argv[1], count );
        window = owner = create( "window", WS_OVERLAPPEDWINDOW, 100, 100, 600, 450, 0 );
        ShowWindow( window, SW_SHOW );
        UpdateWindow( window );
        run( 300 );

        for (j = 0; j < count; j++)
        {
            owner = create( "between", WS_POPUP, 200, 200, 120, 90, owner );
            if (!below) continue;
            ShowWindow( owner, SW_SHOWNOACTIVATE );
            UpdateWindow( owner );
        }
        run( 300 );

        sprintf( title, "last %s %d", argv[1], count );
        if (below)
        {
            hidden = create( "never shown", WS_POPUP, 0, 0, 10, 10, 0 );
            /* its corner is in the last of the row, and only a part of the window is there too */
            last = create( title, WS_POPUP, 310, 280, 80, 60, hidden );
            ShowWindow( last, SW_SHOWNOACTIVATE );
        }
        else
        {
            hidden = 0;
            last = create( title, WS_POPUP | WS_CAPTION | WS_SYSMENU, 220, 220, 260, 160, owner );
            ShowWindow( last, SW_SHOW );
        }
        UpdateWindow( last );
        run( 700 );
        printf( "%s %d shown\n", argv[1], count );
        fprintf( stderr, "### end\n" );

        DestroyWindow( last );
        if (hidden) DestroyWindow( hidden );
        DestroyWindow( window );
        run( 200 );
    }
    return 0;
}
