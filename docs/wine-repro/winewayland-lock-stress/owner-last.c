/* Another thread changes the owner of a dialog without a pause and stops. Is the last owner the one the compositor knows, and did the
 * messages of the program arrive? AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   owner-last.exe [ROUNDS [MS]]     owner-last.py reads its WAYLAND_DEBUG=1 output
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o owner-last.exe owner-last.c -lgdi32 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HWND owners[2], dialog;
static DWORD main_thread, ms;
static LONG changes, last, posted, received;

static DWORD CALLBACK storm( void *arg )
{
    DWORD end = GetTickCount() + ms;
    LONG i = 0, count = (INT_PTR)arg;

    do
    {
        /* back and forth, and at last to the owner that the round asks for */
        SetWindowLongPtrA( dialog, GWLP_HWNDPARENT, (LONG_PTR)owners[i++ % 2] );
        changes++;
        if (!(i % 50) && PostMessageA( dialog, WM_APP, posted, 0 )) posted++;
    } while ((int)(end - GetTickCount()) > 0);
    last = count % 2;
    SetWindowLongPtrA( dialog, GWLP_HWNDPARENT, (LONG_PTR)owners[last] );
    PostThreadMessageA( main_thread, WM_APP + 1, 0, 0 );
    return 0;
}

static LRESULT CALLBACK proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    if (msg == WM_APP)
    {
        if (wparam != received) printf( "message %ld came as number %ld\n", (LONG)wparam, received );
        received++;
    }
    return DefWindowProcA( hwnd, msg, wparam, lparam );
}

int main( int argc, char **argv )
{
    int rounds = argc > 1 ? atoi( argv[1] ) : 20, i;
    WNDCLASSA class = {0};

    ms = argc > 2 ? atoi( argv[2] ) : 200;
    setvbuf( stdout, NULL, _IONBF, 0 );
    setvbuf( stderr, NULL, _IONBF, 0 );
    main_thread = GetCurrentThreadId();
    class.lpfnWndProc = proc;
    class.lpszClassName = "owner-last";
    class.hbrBackground = GetStockObject( WHITE_BRUSH );
    RegisterClassA( &class );
    owners[0] = CreateWindowA( "owner-last", "owner 0", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 50, 50, 400, 300, 0, 0, 0, 0 );
    owners[1] = CreateWindowA( "owner-last", "owner 1", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 500, 50, 400, 300, 0, 0, 0, 0 );
    dialog = CreateWindowA( "owner-last", "dialog", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, 200, 200, 300, 200, owners[0], 0, 0, 0 );

    for (i = 0; i < rounds; i++)
    {
        DWORD begin = GetTickCount(), end = 0, longest = 0;
        HANDLE thread = CreateThread( NULL, 0, storm, (void *)(INT_PTR)(i / 2), 0, NULL );
        MSG msg;

        while (!end || (int)(end - GetTickCount()) > 0)
        {
            DWORD start = GetTickCount();
            BOOL found = PeekMessageA( &msg, 0, 0, 0, PM_REMOVE );
            longest = max( longest, GetTickCount() - start );
            if (!found) MsgWaitForMultipleObjects( 0, NULL, FALSE, 10, QS_ALLINPUT );
            else if (!msg.hwnd && msg.message == WM_APP + 1) end = GetTickCount() + 200;
            else DispatchMessageA( &msg );
        }
        CloseHandle( thread );
        printf( "round %d: %lu ms, the longest PeekMessage %lu ms, %ld changes, %ld of %ld messages\n", i, GetTickCount() - begin, longest, changes, received, posted );
        fprintf( stderr, "### round %d owner %ld messages %ld %ld\n", i, last, received, posted );
    }
    return 0;
}
