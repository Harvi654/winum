/* filter-queue.exe [CASE]
 *
 * Moves the mouse over one window while the program asks for the messages of another one, or for other messages. Then it
 * empties the queue without a filter: how many WM_MOUSEMOVE were waiting, is the last one the last place, are they in order?
 * Windows puts a move into the queue some time after SetCursorPos() returns. So it waits a moment before the queue is emptied, and with
 * 100 moves also after each of them, or the filter would never see one.
 * Don't touch the mouse. The numbers are printed, a wrong last place, a wrong order or more than 2 waiting are judged. Exit code 0, 1 (wrong) or 3 (INVALID).
 * AI-assisted (Claude), original code; LGPL-2.1-or-later.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/watchdog.h"

static HWND a, b;
static int wrong, invalid;

enum filter { NONE, WINDOW, NONCLIENT, KEYS, NOREMOVE, NOREMOVE_WINDOW, NESTED, FILTERS };
static const char *names[FILTERS] = {"no reading", "other window", "WM_NCMOUSEMOVE", "keys", "look only", "look, other window",
                                     "other window in a hook"};

static void nested_peek( void )
{
    MSG msg;
    PeekMessageA( &msg, a, 0, 0, PM_REMOVE );
}

static LRESULT CALLBACK hook( int code, WPARAM wp, LPARAM lp )
{
    static int depth;
    if (code >= 0 && !depth)
    {
        depth++;
        nested_peek();
        depth--;
    }
    return CallNextHookEx( 0, code, wp, lp );
}

static void read_filtered( enum filter filter )
{
    MSG msg;
    switch (filter)
    {
    case WINDOW: PeekMessageA( &msg, a, 0, 0, PM_REMOVE ); break;
    case NONCLIENT: PeekMessageA( &msg, 0, WM_NCMOUSEMOVE, WM_NCMOUSEMOVE, PM_REMOVE ); break;
    case KEYS: PeekMessageA( &msg, 0, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE ); break;
    case NOREMOVE: PeekMessageA( &msg, 0, 0, 0, PM_NOREMOVE ); break;
    case NOREMOVE_WINDOW: PeekMessageA( &msg, a, 0, 0, PM_NOREMOVE ); break;
    case NESTED: PeekMessageA( &msg, b, 0, 0, PM_NOREMOVE ); break;
    default: break;
    }
}

static void pump( DWORD ms )
{
    DWORD start = GetTickCount();
    MSG msg;
    do
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    } while (GetTickCount() - start < ms);
}

static void run( enum filter filter, int moves )
{
    LARGE_INTEGER start, end, frequency;
    int i, waiting = 0, last = -1, backwards = 0;
    HHOOK handle = 0;
    POINT origin = {20, 20}, cursor;
    MSG msg;

    ClientToScreen( b, &origin );
    SetCursorPos( origin.x + 300, origin.y + 100 );
    pump( 100 );
    if (filter == NESTED) handle = SetWindowsHookExA( WH_MOUSE, hook, 0, GetCurrentThreadId() );
    QueryPerformanceFrequency( &frequency );
    QueryPerformanceCounter( &start );
    /* x goes on by one each time, a number of 250 in y */
    for (i = 0; i < moves; i++)
    {
        SetCursorPos( origin.x + i % 250, origin.y + i / 250 );
        if (moves == 100) Sleep( 1 );
        read_filtered( filter );
    }
    QueryPerformanceCounter( &end );
    Sleep( 200 );
    if (handle) UnhookWindowsHookEx( handle );
    while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE ))
    {
        if (msg.message == WM_MOUSEMOVE && msg.hwnd == b)
        {
            int at = ((short)HIWORD( msg.lParam ) - 20) * 250 + (short)LOWORD( msg.lParam ) - 20;
            waiting++;
            if (at < last) backwards++;
            last = at;
        }
        else DispatchMessageA( &msg );
    }
    GetCursorPos( &cursor );
    printf( "%-24s %5d moves: %5d waiting, last %5d, backwards %d, %lld us", names[filter], moves, waiting, last, backwards,
            (end.QuadPart - start.QuadPart) * 1000000 / frequency.QuadPart );
    if (cursor.x != origin.x + (moves - 1) % 250 || cursor.y != origin.y + (moves - 1) / 250 || WindowFromPoint( cursor ) != b)
    {
        invalid++;
        printf( "  INVALID, the mouse is somewhere else\n" );
    }
    /* the limit of 2 is ours, what Windows has is to be measured */
    else if (last != moves - 1 || backwards || waiting > 2)
    {
        wrong++;
        printf( "  BAD\n" );
    }
    else printf( "\n" );
    fflush( stdout );
}

int main( int argc, char **argv )
{
    static const int counts[] = {1, 100, 1000};
    WNDCLASSA class = {0, DefWindowProcA};
    int only = argc > 1 ? atoi( argv[1] ) : -1;
    unsigned int i;
    int filter;

    start_watchdog( 50 );

    class.hInstance = GetModuleHandleA( NULL );
    class.hCursor = LoadCursorA( NULL, (LPCSTR)IDC_ARROW );
    class.hbrBackground = GetStockObject( WHITE_BRUSH );
    class.lpszClassName = "filter-queue";
    RegisterClassA( &class );
    a = CreateWindowExA( WS_EX_TOPMOST, "filter-queue", "a", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 50, 50, 200, 200, 0, 0, class.hInstance, NULL );
    b = CreateWindowExA( WS_EX_TOPMOST, "filter-queue", "b", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 300, 50, 500, 400, 0, 0, class.hInstance, NULL );
    pump( 500 );
    for (filter = 0; filter < FILTERS; filter++)
        for (i = 0; i < 3; i++)
            if (only < 0 || only == filter) run( filter, counts[i] );
    DestroyWindow( a );
    DestroyWindow( b );
    printf( "wrong %d, invalid %d  %s\n", wrong, invalid, invalid ? "INVALID" : wrong ? "FAILED" : "PASSED" );
    return invalid ? 3 : wrong ? 1 : 0;
}
