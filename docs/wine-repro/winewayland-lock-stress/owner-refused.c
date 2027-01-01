/* A thread changes the owner of a dialog, and the message about that is refused. In the meantime another thread has changed the owner again and
 * relies on that message. Nothing else is changed after that. Is the last owner the one the compositor knows?
 * Needs a build with patches/debug/win32u-post-test. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   owner-refused.exe FILE [ROUNDS]     FILE is the one of WINUM_POST_TEST. owner-last.py reads the WAYLAND_DEBUG=1 output
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o owner-refused.exe owner-refused.c -lgdi32 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static HWND owners[3], dialog;
static const char *name;
static int used;

static DWORD CALLBACK change( void *arg )
{
    SetWindowLongPtrA( dialog, GWLP_HWNDPARENT, (LONG_PTR)owners[(INT_PTR)arg] );
    return 0;
}

static void pump( DWORD ms )
{
    DWORD end = GetTickCount() + ms;
    MSG msg;

    while ((int)(end - GetTickCount()) > 0)
    {
        while (PeekMessageA( &msg, 0, 0, 0, PM_REMOVE )) DispatchMessageA( &msg );
        Sleep( 5 );
    }
}

int main( int argc, char **argv )
{
    int rounds = argc > 2 ? atoi( argv[2] ) : 6, i, j;
    WNDCLASSA class = {0};
    char title[16];

    if (argc < 2) { printf( "INVALID no file\n" ); return 2; }
    name = argv[1];
    setvbuf( stdout, NULL, _IONBF, 0 );
    setvbuf( stderr, NULL, _IONBF, 0 );
    class.lpfnWndProc = DefWindowProcA;
    class.lpszClassName = "owner-refused";
    class.hbrBackground = GetStockObject( WHITE_BRUSH );
    RegisterClassA( &class );
    for (i = 0; i < 3; i++)
    {
        sprintf( title, "owner %d", i );
        owners[i] = CreateWindowA( "owner-refused", title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, 50 + 300 * i, 50, 280, 300, 0, 0, 0, 0 );
    }
    dialog = CreateWindowA( "owner-refused", "dialog", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, 200, 200, 300, 200, owners[0], 0, 0, 0 );
    pump( 1000 );

    for (i = 0; i < rounds; i++)
    {
        HANDLE threads[2];
        FILE *file = fopen( name, "w" );

        if (!file) { printf( "INVALID can't write the file\n" ); return 2; }
        fprintf( file, "300\n" );
        fclose( file );
        /* the first one waits for 300 ms in front of the queue, and is refused then */
        threads[0] = CreateThread( NULL, 0, change, (void *)(INT_PTR)((i + 1) % 3), 0, NULL );
        pump( 100 );
        threads[1] = CreateThread( NULL, 0, change, (void *)(INT_PTR)((i + 2) % 3), 0, NULL );
        while (WaitForMultipleObjects( 2, threads, TRUE, 0 ) == WAIT_TIMEOUT) pump( 10 );
        for (j = 0; j < 2; j++) CloseHandle( threads[j] );
        pump( 500 );
        if ((file = fopen( name, "r" ))) fclose( file );
        else used++;
        fprintf( stderr, "### round %d owner %d messages 0 0\n", i, (i + 2) % 3 );
        pump( 50 );
        /* the next round begins with the owner it expects */
        change( (void *)(INT_PTR)((i + 1) % 3) );
        pump( 200 );
    }
    printf( "%d rounds, refused in %d\n", rounds, used );
    if (used != rounds) printf( "INVALID the build doesn't refuse the message\n" );
    return used != rounds ? 2 : 0;
}
