/* Changes the owners of windows at random. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   owner-stress.exe [seconds [seed]]
 *
 * Eight windows with a caption or without one. Each step gives one of them another owner, takes the owner away, exchanges the owner and the owned one, hides, shows,
 * minimizes, restores, destroys or makes one. On Wayland a circle of parents ends the program. owner-stress.py reads the log of the protocol for that. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HWND windows[8];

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
    return CreateWindowExW( 0, L"stress", L"stress", style | (rand() % 4 ? WS_VISIBLE : 0), 40 * i, 30 * i, 260, 180, owner, 0, 0, 0 );
}

/* a circle of owners is not what this looks for */
static BOOL is_owned_by( HWND hwnd, HWND owner )
{
    for (; hwnd; hwnd = GetWindow( hwnd, GW_OWNER )) if (hwnd == owner) return TRUE;
    return FALSE;
}

int main( int argc, char **argv )
{
    WNDCLASSW cls = { 0, DefWindowProcW };
    DWORD end = GetTickCount() + (argc > 1 ? atoi( argv[1] ) : 10) * 1000;
    int i, j, count = 0, alive = 0, changed = 0, exchanged = 0;

    srand( argc > 2 ? atoi( argv[2] ) : 1 );
    cls.lpszClassName = L"stress";
    cls.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassW( &cls );
    for (i = 0; i < 8; i++) windows[i] = create( i, i ? windows[rand() % i] : 0 );
    pump( 500 );

    while ((int)(end - GetTickCount()) > 0)
    {
        i = rand() % 8;
        j = rand() % 8;
        if (!IsWindow( windows[i] )) windows[i] = create( i, i != j && IsWindow( windows[j] ) ? windows[j] : 0 );
        else switch (rand() % 10)
        {
        case 0: case 1: case 2:
            if (!IsWindow( windows[j] ) || is_owned_by( windows[j], windows[i] )) break;
            SetWindowLongPtrW( windows[i], GWLP_HWNDPARENT, (LONG_PTR)windows[j] );
            changed++;
            break;
        case 3: case 4:
        {
            HWND owner = GetWindow( windows[i], GW_OWNER );
            if (!owner) break;
            SetWindowLongPtrW( windows[i], GWLP_HWNDPARENT, 0 );
            if (rand() % 2) pump( rand() % 20 );
            if (!is_owned_by( windows[i], owner )) SetWindowLongPtrW( owner, GWLP_HWNDPARENT, (LONG_PTR)windows[i] );
            exchanged++;
            break;
        }
        case 5: SetWindowLongPtrW( windows[i], GWLP_HWNDPARENT, 0 ); break;
        case 6: ShowWindow( windows[i], IsWindowVisible( windows[i] ) ? SW_HIDE : SW_SHOW ); break;
        case 7: ShowWindow( windows[i], IsIconic( windows[i] ) ? SW_RESTORE : SW_MINIMIZE ); break;
        case 8: DestroyWindow( windows[i] ); break;
        case 9: SetWindowPos( windows[i], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE ); break;
        }
        count++;
        if (rand() % 3) pump( rand() % 30 );
    }
    pump( 300 );
    for (i = 0; i < 8; i++) alive += IsWindow( windows[i] );
    printf( "%d steps, %d new owners, %d exchanged, %d windows at the end\n", count, changed, exchanged, alive );
    return 0;
}
