/* Changes the owners of windows at random. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   owner-stress.exe [seconds [seed [threads]]]
 *
 * Eight windows with a caption or without one. Each step gives one of them another owner, takes the owner away, exchanges the owner and the owned one, hides, shows,
 * minimizes, restores, destroys or makes one. On Wayland a circle of parents ends the program. owner-stress.py reads the log of the protocol for that.
 * With threads, each has its own windows, and they own those of the others. MALLOC_PERTURB_=165 in the environment makes the use of freed memory visible. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#define PER_THREAD 8
static HWND windows[PER_THREAD * 4];
static int threads = 1, seed = 1;
static DWORD end_time;
static LONG count, changed, exchanged, destroyed;

static void pump( int ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    do
    {
        while (PeekMessageW( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageW( &msg );
        if ((int)(end - GetTickCount()) > 0) MsgWaitForMultipleObjects( 0, NULL, FALSE, 2, QS_ALLINPUT );
    } while ((int)(end - GetTickCount()) > 0);
}

static HWND create( int i, HWND owner )
{
    DWORD style = rand() % 4 ? WS_POPUP | WS_CAPTION | WS_SYSMENU : WS_POPUP;
    return CreateWindowExW( 0, L"stress", L"stress", style | (rand() % 4 ? WS_VISIBLE : 0), 40 * (i % 12), 30 * (i % 12), 260, 180, owner, 0, 0, 0 );
}

/* a circle of owners is not what this looks for */
static BOOL is_owned_by( HWND hwnd, HWND owner )
{
    int depth = 0;
    for (; hwnd && depth++ < 64; hwnd = GetWindow( hwnd, GW_OWNER )) if (hwnd == owner) return TRUE;
    return FALSE;
}

static DWORD WINAPI run( void *arg )
{
    int first = (INT_PTR)arg * PER_THREAD, i, j;

    srand( seed * 16 + (INT_PTR)arg );
    for (i = first; i < first + PER_THREAD; i++) windows[i] = create( i, i ? windows[rand() % i] : 0 );
    pump( 500 );

    while ((int)(end_time - GetTickCount()) > 0)
    {
        i = first + rand() % PER_THREAD;
        j = rand() % (threads * PER_THREAD);
        if (!IsWindow( windows[i] )) windows[i] = create( i, i != j && IsWindow( windows[j] ) ? windows[j] : 0 );
        else switch (rand() % 10)
        {
        case 0: case 1: case 2:
            if (!IsWindow( windows[j] ) || is_owned_by( windows[j], windows[i] )) break;
            SetWindowLongPtrW( windows[i], GWLP_HWNDPARENT, (LONG_PTR)windows[j] );
            InterlockedIncrement( &changed );
            break;
        case 3: case 4:
        {
            HWND owner = GetWindow( windows[i], GW_OWNER );
            if (!owner) break;
            SetWindowLongPtrW( windows[i], GWLP_HWNDPARENT, 0 );
            if (rand() % 2) pump( rand() % 20 );
            if (!is_owned_by( windows[i], owner )) SetWindowLongPtrW( owner, GWLP_HWNDPARENT, (LONG_PTR)windows[i] );
            InterlockedIncrement( &exchanged );
            break;
        }
        case 5: SetWindowLongPtrW( windows[i], GWLP_HWNDPARENT, 0 ); break;
        case 6: ShowWindow( windows[i], IsWindowVisible( windows[i] ) ? SW_HIDE : SW_SHOW ); break;
        case 7: ShowWindow( windows[i], IsIconic( windows[i] ) ? SW_RESTORE : SW_MINIMIZE ); break;
        case 8: if (DestroyWindow( windows[i] )) InterlockedIncrement( &destroyed ); break;
        case 9: SetWindowPos( windows[i], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE ); break;
        }
        InterlockedIncrement( &count );
        if (rand() % 3) pump( rand() % 30 );
    }
    /* the others may still send messages */
    pump( 1500 );
    return 0;
}

int main( int argc, char **argv )
{
    WNDCLASSW cls = { 0, DefWindowProcW };
    HANDLE handles[4];
    int i, alive = 0;

    if (argc > 2) seed = atoi( argv[2] );
    if (argc > 3) threads = max( 1, min( 4, atoi( argv[3] ) ) );
    end_time = GetTickCount() + (argc > 1 ? atoi( argv[1] ) : 10) * 1000;
    cls.lpszClassName = L"stress";
    cls.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW( &cls );
    for (i = 0; i < threads; i++) handles[i] = CreateThread( NULL, 0, run, (void *)(INT_PTR)i, 0, NULL );
    if (WaitForMultipleObjects( threads, handles, TRUE, (end_time - GetTickCount()) + 20000 ) == WAIT_TIMEOUT)
    {
        printf( "INVALID a thread hangs, %ld steps\n", count );
        return 2;
    }
    for (i = 0; i < threads * PER_THREAD; i++) alive += IsWindow( windows[i] );
    printf( "%d threads, %ld steps, %ld new owners, %ld exchanged, %ld destroyed, %d windows at the end\n", threads, count, changed, exchanged, destroyed, alive );
    return 0;
}
