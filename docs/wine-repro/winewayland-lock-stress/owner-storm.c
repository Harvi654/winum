/* The owners of a window go in a circle, and other threads change the circle all the time. Does a move of the window end? For R128.
 * AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   owner-storm.exe [SECONDS [THREADS [PAUSE]]]     ends by itself. PAUSE is in ms, between the changes of a thread
 *
 * The server allows no circle of owners, but an owner may be a child, and lie in a window that is owned itself. Three toplevels own each other
 * that way. A small window is owned by the first one, and is moved, hidden and shown. So the driver walks along the circle each time. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
static HWND top[3], child[3], small;
static volatile LONG stop, changes, refused, rounds;
static int pause; static volatile LONG moving, messages;
static DWORD CALLBACK change( void *arg )
{
    unsigned int seed = (UINT_PTR)arg * 7919 + 1;
    while (!stop)
    {
        int i, j;
        seed = seed * 1103515245 + 12345;
        i = (seed >> 16) % 3; j = (i + 1 + (seed >> 20) % 2) % 3;
        SetLastError( 0 );
        SetWindowLongPtrA( top[i], GWLP_HWNDPARENT, (LONG_PTR)child[j] );
        InterlockedIncrement( GetLastError() ? &refused : &changes );
        if (pause) Sleep( pause );
    }
    return 0;
}
static DWORD CALLBACK watch( void *arg )
{
    LONG last = -1;
    while (!stop)
    {
        Sleep( 5000 );
        if (!stop && rounds == last) { printf( "STUCK after %ld rounds, %ld changes. The first thread %s, %ld messages handled\n", rounds, changes, moving ? "is in SetWindowPos()" : "handles messages", messages ); fflush( stdout ); if (getenv( "STAY" )) Sleep( 20000 ); TerminateProcess( GetCurrentProcess(), 1 ); }
        last = rounds;
    }
    return 0;
}
static void pump( void ) { MSG msg; while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) { DispatchMessageA( &msg ); messages++; } }
int main( int argc, char **argv )
{
    /* without a pause the messages alone that each change gives keep the first thread busy */
    int seconds = argc > 1 ? atoi( argv[1] ) : 15, threads = argc > 2 ? atoi( argv[2] ) : 3, i;
    DWORD longest = 0, begin, end; HANDLE handles[16]; const UINT flags = SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE;
    WNDCLASSA class = { 0, DefWindowProcA }; class.hInstance = GetModuleHandleA( NULL ); class.lpszClassName = "owner-storm"; class.hbrBackground = GetStockObject( WHITE_BRUSH );
    pause = argc > 3 ? atoi( argv[3] ) : 1;
    RegisterClassA( &class );
    for (i = 0; i < 3; i++)
    {
        top[i] = CreateWindowA( "owner-storm", "top", WS_OVERLAPPEDWINDOW | (i ? 0 : WS_VISIBLE), 50 + 100 * i, 50 + 60 * i, 400, 300, 0, 0, 0, 0 );
        child[i] = CreateWindowA( "owner-storm", "child", WS_CHILD | WS_VISIBLE, 0, 0, 50, 50, top[i], 0, 0, 0 );
    }
    for (i = 0; i < 3; i++) SetWindowLongPtrA( top[i], GWLP_HWNDPARENT, (LONG_PTR)child[(i + 1) % 3] );
    printf( "owners in a circle: %d of 3\n", (GetWindow( top[0], GW_OWNER ) != 0) + (GetWindow( top[1], GW_OWNER ) != 0) + (GetWindow( top[2], GW_OWNER ) != 0) );
    small = CreateWindowA( "owner-storm", "small", WS_POPUP, 100, 100, 60, 40, child[1], 0, 0, 0 );
    CloseHandle( CreateThread( NULL, 0, watch, NULL, 0, NULL ) );
    for (i = 0; i < threads && i < 16; i++) handles[i] = CreateThread( NULL, 0, change, (void *)(INT_PTR)(i + 1), 0, NULL );
    end = GetTickCount() + seconds * 1000;
    while ((int)(end - GetTickCount()) > 0)
    {
        begin = GetTickCount(); moving = 1;
        SetWindowPos( small, 0, 100 + rounds % 200, 100, 0, 0, flags | (rounds % 8 == 7 ? SWP_HIDEWINDOW : SWP_SHOWWINDOW) );
        longest = max( longest, GetTickCount() - begin ); moving = 0;
        pump(); rounds++;
    }
    stop = 1;
    for (i = 0; i < threads && i < 16; i++) while (MsgWaitForMultipleObjects( 1, &handles[i], FALSE, 5000, QS_ALLINPUT ) == WAIT_OBJECT_0 + 1) pump();
    printf( "%ld moves, the longest %lu ms, owners changed %ld times, refused %ld\nEND\n", rounds, longest, changes, refused );
    return 0;
}
