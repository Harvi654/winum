/* A thread changes the owner of a dialog, and the message about that is refused. In the meantime another thread has changed the owner again and
 * relies on that message. Nothing else is changed after that. Is the last owner the one the compositor knows?
 * Needs a build with patches/debug/win32u-post-test. AI-assisted (Claude), original code; LGPL-2.1-or-later.
 *
 *   owner-refused.exe FILE [ROUNDS] [REFUSALS]     FILE is the one of WINUM_POST_TEST. So many messages in a row are refused, 1 if nothing is given
 *   owner-refused.exe FILE storm                   three threads change the owner without a pause for 3 s, and each message is refused. How long does
 *                                                  one call take? Then the server takes them again, and the last change must arrive
 * owner-last.py reads the WAYLAND_DEBUG=1 output. More than one refusal needs version 3 of the test patch.
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -o owner-refused.exe owner-refused.c -lgdi32 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HWND owners[3], dialog;
static const char *name;
static int used;

static DWORD CALLBACK change( void *arg )
{
    SetWindowLongPtrA( dialog, GWLP_HWNDPARENT, (LONG_PTR)owners[(INT_PTR)arg] );
    return 0;
}

static volatile LONG stop, calls, longest;

static DWORD CALLBACK change_always( void *arg )
{
    LARGE_INTEGER freq, start, end;
    INT_PTR i;
    LONG us, old;

    QueryPerformanceFrequency( &freq );
    for (i = (INT_PTR)arg; !stop; i++)
    {
        QueryPerformanceCounter( &start );
        change( (void *)(i % 3) );
        QueryPerformanceCounter( &end );
        us = (end.QuadPart - start.QuadPart) * 1000000 / freq.QuadPart;
        while (us > (old = longest) && InterlockedCompareExchange( &longest, us, old ) != old) {}
        InterlockedIncrement( &calls );
    }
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
    int rounds = argc > 2 ? atoi( argv[2] ) : 6, refusals = argc > 3 ? atoi( argv[3] ) : 1, i, j;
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

    if (argc > 2 && !strcmp( argv[2], "storm" ))
    {
        HANDLE threads[3];
        FILE *file = fopen( name, "w" );

        if (!file) { printf( "INVALID can't write the file\n" ); return 2; }
        fprintf( file, "0 -1\n" );
        fclose( file );
        for (i = 0; i < 3; i++) threads[i] = CreateThread( NULL, 0, change_always, (void *)(INT_PTR)i, 0, NULL );
        pump( 3000 );
        printf( "%ld calls in 3 s, the longest %ld us\n", calls, longest );
        remove( name );
        stop = 1;
        for (i = 0; i < 100 && WaitForMultipleObjects( 3, threads, TRUE, 0 ) == WAIT_TIMEOUT; i++) pump( 20 );
        if (i == 100) { printf( "INVALID a thread doesn't come back\n" ); return 2; }
        pump( 100 );
        for (i = 0; i < 2; i++)
        {
            threads[0] = CreateThread( NULL, 0, change, (void *)(INT_PTR)i, 0, NULL );
            while (WaitForSingleObject( threads[0], 0 ) == WAIT_TIMEOUT) pump( 10 );
        }
        pump( 500 );
        fprintf( stderr, "### round 0 owner 1 messages 0 0\n" );
        pump( 200 );
        return 0;
    }

    for (i = 0; i < rounds; i++)
    {
        HANDLE threads[2];
        FILE *file = fopen( name, "w" );

        if (!file) { printf( "INVALID can't write the file\n" ); return 2; }
        fprintf( file, "300 %d\n", refusals );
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
